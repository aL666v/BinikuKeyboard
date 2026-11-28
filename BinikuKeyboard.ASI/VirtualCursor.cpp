#include "VirtualCursor.h"
#include "Logger.h"

#include <cstdint>
#include <cstring>
#include <stdio.h>
#include <string.h>

namespace
{
    using GetCursorPosFn = BOOL(WINAPI*)(LPPOINT);
    using SetCursorPosFn = BOOL(WINAPI*)(int, int);

    SRWLOCK g_virtualCursorLock = SRWLOCK_INIT;
    GetCursorPosFn g_realGetCursorPos = nullptr;
    SetCursorPosFn g_realSetCursorPos = nullptr;
    POINT g_virtualScreenPoint{};
    bool g_virtualCursorActive = false;
    bool g_physicalClickTakeoverEnabled = true;
    bool g_hooksInstalled = false;

    bool PhysicalLeftButtonDown() noexcept
    {
        // PostMessage-based keyboard clicks do not change this physical state.
        return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    }

    BOOL WINAPI HookGetCursorPos(LPPOINT point)
    {
        if (!point)
        {
            SetLastError(ERROR_NOACCESS);
            return FALSE;
        }

        GetCursorPosFn realFunction = g_realGetCursorPos;
        if (!realFunction)
        {
            SetLastError(ERROR_PROC_NOT_FOUND);
            return FALSE;
        }

        POINT physical{};
        if (!realFunction(&physical))
            return FALSE;

        bool reportClickTakeover = false;
        AcquireSRWLockExclusive(&g_virtualCursorLock);
        // Moving the physical mouse alone no longer disables virtual mode.
        // A deliberate physical left-click can return control to the real mouse.
        if (g_virtualCursorActive && g_physicalClickTakeoverEnabled && PhysicalLeftButtonDown())
        {
            g_virtualCursorActive = false;
            reportClickTakeover = true;
        }

        *point = g_virtualCursorActive ? g_virtualScreenPoint : physical;
        ReleaseSRWLockExclusive(&g_virtualCursorLock);

        if (reportClickTakeover)
            PluginLog("Physical left-click detected; virtual cursor released and native mouse control restored. Physical movement alone is ignored while virtual mode is active.");
        return TRUE;
    }

    BOOL WINAPI HookSetCursorPos(int x, int y)
    {
        SetCursorPosFn realFunction = g_realSetCursorPos;
        bool handledVirtually = false;
        bool reportClickTakeover = false;

        AcquireSRWLockExclusive(&g_virtualCursorLock);
        if (g_virtualCursorActive && g_physicalClickTakeoverEnabled && PhysicalLeftButtonDown())
        {
            g_virtualCursorActive = false;
            reportClickTakeover = true;
        }
        if (g_virtualCursorActive)
        {
            // Preserve AI6WIN's requested cursor position internally, without
            // changing the operating-system cursor.
            g_virtualScreenPoint.x = x;
            g_virtualScreenPoint.y = y;
            handledVirtually = true;
        }
        ReleaseSRWLockExclusive(&g_virtualCursorLock);

        if (reportClickTakeover)
            PluginLog("Physical left-click detected during SetCursorPos; native mouse control restored.");

        if (handledVirtually)
            return TRUE;
        if (!realFunction)
        {
            SetLastError(ERROR_PROC_NOT_FOUND);
            return FALSE;
        }
        return realFunction(x, y);
    }

    bool PatchImport(HMODULE gameModule, const char* dllName, const char* functionName,
        void* replacement, void** original, unsigned& patchedCount) noexcept
    {
        if (!gameModule || !dllName || !functionName || !replacement || !original)
            return false;

        auto* base = reinterpret_cast<unsigned char*>(gameModule);
        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE)
            return false;

        auto* nt = reinterpret_cast<IMAGE_NT_HEADERS32*>(base + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE ||
            nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386)
            return false;

        const IMAGE_DATA_DIRECTORY importDirectory =
            nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        if (importDirectory.VirtualAddress == 0 || importDirectory.Size == 0)
            return false;

        auto* descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
            base + importDirectory.VirtualAddress);

        bool found = false;
        for (; descriptor->Name != 0; ++descriptor)
        {
            const char* importedDll = reinterpret_cast<const char*>(base + descriptor->Name);
            if (_stricmp(importedDll, dllName) != 0)
                continue;

            if (descriptor->OriginalFirstThunk == 0 || descriptor->FirstThunk == 0)
                continue;

            auto* names = reinterpret_cast<IMAGE_THUNK_DATA32*>(base + descriptor->OriginalFirstThunk);
            auto* functions = reinterpret_cast<IMAGE_THUNK_DATA32*>(base + descriptor->FirstThunk);
            for (; names->u1.AddressOfData != 0; ++names, ++functions)
            {
                if (IMAGE_SNAP_BY_ORDINAL32(names->u1.Ordinal))
                    continue;

                auto* importByName = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(
                    base + names->u1.AddressOfData);
                const char* importedFunction = reinterpret_cast<const char*>(importByName->Name);
                if (std::strcmp(importedFunction, functionName) != 0)
                    continue;

                DWORD oldProtection = 0;
                if (!VirtualProtect(&functions->u1.Function, sizeof(functions->u1.Function),
                    PAGE_EXECUTE_READWRITE, &oldProtection))
                    continue;

                const DWORD previousAddress = functions->u1.Function;
                if (!*original)
                    *original = reinterpret_cast<void*>(static_cast<uintptr_t>(previousAddress));

                InterlockedExchange(
                    reinterpret_cast<volatile LONG*>(&functions->u1.Function),
                    static_cast<LONG>(reinterpret_cast<uintptr_t>(replacement)));

                DWORD ignored = 0;
                VirtualProtect(&functions->u1.Function, sizeof(functions->u1.Function),
                    oldProtection, &ignored);
                FlushInstructionCache(GetCurrentProcess(), &functions->u1.Function,
                    sizeof(functions->u1.Function));

                ++patchedCount;
                found = true;
            }
        }
        return found;
    }
}

namespace biniku
{
    bool InstallVirtualCursorHooks(HMODULE gameModule) noexcept
    {
        if (g_hooksInstalled)
            return true;

        unsigned getCount = 0;
        unsigned setCount = 0;
        void* originalGet = nullptr;
        void* originalSet = nullptr;
        const bool getFound = PatchImport(gameModule, "USER32.dll", "GetCursorPos",
            reinterpret_cast<void*>(&HookGetCursorPos), &originalGet, getCount);
        const bool setFound = PatchImport(gameModule, "USER32.dll", "SetCursorPos",
            reinterpret_cast<void*>(&HookSetCursorPos), &originalSet, setCount);
        g_realGetCursorPos = reinterpret_cast<GetCursorPosFn>(originalGet);
        g_realSetCursorPos = reinterpret_cast<SetCursorPosFn>(originalSet);

        char message[256]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "Virtual cursor IAT hooks: GetCursorPos=%s (%u slot(s)); SetCursorPos=%s (%u slot(s)).",
            getFound ? "installed" : "not found/failed", getCount,
            setFound ? "installed" : "not found/failed", setCount);
        PluginLog(message);

        g_hooksInstalled = getFound && setFound &&
            g_realGetCursorPos != nullptr && g_realSetCursorPos != nullptr;
        if (g_hooksInstalled)
            PluginLog("AI6WIN cursor API virtualization is ready. Physical mouse movement will not end virtual mode; a physical left-click can restore native mouse control.");
        else
            PluginLog("Virtual cursor API hooks are incomplete. Inspect the import table before relying on this backend.");

        return g_hooksInstalled;
    }

    void SetPhysicalMouseClickTakeoverEnabled(bool enabled) noexcept
    {
        AcquireSRWLockExclusive(&g_virtualCursorLock);
        g_physicalClickTakeoverEnabled = enabled;
        ReleaseSRWLockExclusive(&g_virtualCursorLock);
    }

    bool DeactivateVirtualCursor() noexcept
    {
        AcquireSRWLockExclusive(&g_virtualCursorLock);
        const bool wasActive = g_virtualCursorActive;
        g_virtualCursorActive = false;
        ReleaseSRWLockExclusive(&g_virtualCursorLock);
        return wasActive;
    }

    bool SetVirtualCursorClientPoint(HWND gameWindow, int clientX, int clientY) noexcept
    {
        if (!g_hooksInstalled || !gameWindow || !IsWindow(gameWindow) ||
            !g_realGetCursorPos || !g_realSetCursorPos)
            return false;

        RECT client{};
        if (!GetClientRect(gameWindow, &client) ||
            clientX < 0 || clientY < 0 || clientX >= client.right || clientY >= client.bottom)
            return false;

        POINT screenPoint{ clientX, clientY };
        if (!ClientToScreen(gameWindow, &screenPoint))
            return false;

        bool newlyActivated = false;
        AcquireSRWLockExclusive(&g_virtualCursorLock);
        newlyActivated = !g_virtualCursorActive;
        g_virtualScreenPoint = screenPoint;
        g_virtualCursorActive = true;
        ReleaseSRWLockExclusive(&g_virtualCursorLock);

        if (newlyActivated)
        {
            char message[224]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "Virtual cursor activated at game client (%d, %d); desktop cursor position is unchanged. Physical mouse motion will be ignored until click takeover or movement disable.",
                clientX, clientY);
            PluginLog(message);
        }
        return true;
    }
}
