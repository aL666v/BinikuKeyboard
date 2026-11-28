#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <cstdint>
#include <cstring>
#include <cstdio>

#include "CaptionPatches.h"
#include "Logger.h"

namespace
{
    // Verified against the AI6WIN.exe distributed in yountl/biniku.
    // The user's earlier DUMPBIN output places GetPrivateProfileIntA at
    // 0x00400000 + 0x000B10B4, matching that same executable layout.
    constexpr DWORD kExpectedPeTimestamp = 0x47DA398E;
    constexpr DWORD kExpectedImageBase = 0x00400000;
    constexpr DWORD kHighestPatchEnd = 0x000BDE1B;

    // Original CP932 bytes at each destination in the verified AI6WIN.exe.
    // Keep these exact byte checks; do not patch an unknown executable build.
    constexpr BYTE kOriginalOutsidePrompt[] = {
        0x83, 0x41, 0x83, 0x43, 0x83, 0x52, 0x83, 0x93, 0x82, 0xC5,
        0x89, 0xE6, 0x96, 0xCA, 0x82, 0xF0, 0x83, 0x4E, 0x83, 0x8A,
        0x83, 0x62, 0x83, 0x4E, 0x82, 0xB5, 0x82, 0xC4, 0x82, 0xAD,
        0x82, 0xBE, 0x82, 0xB3, 0x82, 0xA2, 0x00
    };
    constexpr BYTE kOriginalObserve[] = {
        0x20, 0x8C, 0xA9, 0x82, 0xE9, 0x81, 0x45, 0x92, 0xB2, 0x82,
        0xD7, 0x82, 0xE9, 0x20, 0x00, 0x00, 0x20, 0x81, 0x40
    };
    constexpr BYTE kOriginalHit[] = {
        0x81, 0x40, 0x89, 0xA3, 0x82, 0xE9, 0x81, 0x45, 0x92, 0x40,
        0x82, 0xAD, 0x81
    };
    constexpr BYTE kOriginalTouch[] = {
        0x81, 0x40, 0x81, 0x40, 0x82, 0xB3, 0x82
    };

    // The replacement buffers intentionally include the terminating NUL.
    constexpr char kOutsidePrompt[] = "Please click on a spot in the screen";
    constexpr char kObserve[] = " Observe / Examine";
    constexpr char kHit[] = " Hit / Knock";
    constexpr char kTouch[] = " Touch";

    static_assert(sizeof(kOutsidePrompt) == sizeof(kOriginalOutsidePrompt), "Outside prompt length mismatch");
    static_assert(sizeof(kObserve) == sizeof(kOriginalObserve), "Observe caption length mismatch");
    static_assert(sizeof(kHit) == sizeof(kOriginalHit), "Hit caption length mismatch");
    static_assert(sizeof(kTouch) == sizeof(kOriginalTouch), "Touch caption length mismatch");

    struct PatchSpec
    {
        const char* name;
        DWORD rva;
        const BYTE* original;
        const char* replacement;
        SIZE_T size;
    };

    constexpr PatchSpec kPatches[] = {
        { "Outside-window prompt", 0x000BDD7C, kOriginalOutsidePrompt, kOutsidePrompt, sizeof(kOutsidePrompt) },
        { "Observe / Examine",     0x000BDDA4, kOriginalObserve,       kObserve,       sizeof(kObserve) },
        { "Hit / Knock",            0x000BDDC4, kOriginalHit,          kHit,           sizeof(kHit) },
        { "Touch",                  0x000BDE14, kOriginalTouch,        kTouch,         sizeof(kTouch) }
    };

    enum class PatchState
    {
        Original,
        AlreadyTranslated,
        Unknown
    };

    PatchState InspectPatch(const BYTE* address, const PatchSpec& patch) noexcept
    {
        if (std::memcmp(address, patch.replacement, patch.size) == 0)
            return PatchState::AlreadyTranslated;
        if (std::memcmp(address, patch.original, patch.size) == 0)
            return PatchState::Original;
        return PatchState::Unknown;
    }

    bool WritePatch(BYTE* address, const PatchSpec& patch, DWORD& oldProtection) noexcept
    {
        oldProtection = 0;
        if (!VirtualProtect(address, patch.size, PAGE_EXECUTE_READWRITE, &oldProtection))
            return false;

        std::memcpy(address, patch.replacement, patch.size);
        FlushInstructionCache(GetCurrentProcess(), address, patch.size);

        DWORD ignored = 0;
        if (!VirtualProtect(address, patch.size, oldProtection, &ignored))
        {
            const DWORD restoreError = GetLastError();
            char message[256]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "WARNING: wrote '%s' but could not restore page protection (error %lu); attempting to undo this write.",
                patch.name, static_cast<unsigned long>(restoreError));
            CaptionLog(message);

            // This patch is not yet in the caller's rollback list. Try to put
            // the original bytes back here before returning failure.
            DWORD temporaryProtection = 0;
            if (VirtualProtect(address, patch.size, PAGE_EXECUTE_READWRITE, &temporaryProtection))
            {
                std::memcpy(address, patch.original, patch.size);
                FlushInstructionCache(GetCurrentProcess(), address, patch.size);
                DWORD ignoredAgain = 0;
                if (!VirtualProtect(address, patch.size, oldProtection, &ignoredAgain))
                    CaptionLog("WARNING: reverted the current caption bytes, but the page protection still could not be restored.");
            }
            else
            {
                CaptionLog("ROLLBACK FAILED: could not regain write access to undo the current caption write.");
            }
            return false;
        }

        return true;
    }

    void RollBack(BYTE* imageBase, const PatchSpec* applied, SIZE_T appliedCount) noexcept
    {
        while (appliedCount > 0)
        {
            const PatchSpec& patch = applied[--appliedCount];
            BYTE* address = imageBase + patch.rva;
            DWORD oldProtection = 0;
            if (!VirtualProtect(address, patch.size, PAGE_EXECUTE_READWRITE, &oldProtection))
            {
                char message[256]{};
                _snprintf_s(message, sizeof(message), _TRUNCATE,
                    "ROLLBACK FAILED for '%s' (VirtualProtect error %lu).",
                    patch.name, static_cast<unsigned long>(GetLastError()));
                CaptionLog(message);
                continue;
            }

            std::memcpy(address, patch.original, patch.size);
            FlushInstructionCache(GetCurrentProcess(), address, patch.size);
            DWORD ignored = 0;
            if (!VirtualProtect(address, patch.size, oldProtection, &ignored))
            {
                char message[256]{};
                _snprintf_s(message, sizeof(message), _TRUNCATE,
                    "WARNING: rolled back '%s' but could not restore page protection (error %lu).",
                    patch.name, static_cast<unsigned long>(GetLastError()));
                CaptionLog(message);
            }
        }
    }

    bool ValidateGameImage(BYTE* imageBase) noexcept
    {
        if (imageBase == nullptr)
        {
            CaptionLog("ERROR: GetModuleHandleW(nullptr) returned null.");
            return false;
        }

        const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(imageBase);
        if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 0x100000)
        {
            CaptionLog("ERROR: main module does not have a valid DOS header.");
            return false;
        }

        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(imageBase + dos->e_lfanew);
        if (nt->Signature != IMAGE_NT_SIGNATURE || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386 ||
            nt->OptionalHeader.Magic != IMAGE_NT_OPTIONAL_HDR32_MAGIC)
        {
            CaptionLog("ERROR: main module is not the expected 32-bit PE executable.");
            return false;
        }

        if (nt->OptionalHeader.ImageBase != kExpectedImageBase ||
            nt->FileHeader.TimeDateStamp != kExpectedPeTimestamp ||
            nt->OptionalHeader.SizeOfImage < kHighestPatchEnd)
        {
            char message[320]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "ERROR: unsupported AI6WIN.exe build. ImageBase=0x%08lX Timestamp=0x%08lX SizeOfImage=0x%08lX.",
                static_cast<unsigned long>(nt->OptionalHeader.ImageBase),
                static_cast<unsigned long>(nt->FileHeader.TimeDateStamp),
                static_cast<unsigned long>(nt->OptionalHeader.SizeOfImage));
            CaptionLog(message);
            CaptionLog("Expected ImageBase=0x00400000 Timestamp=0x47DA398E and image size covering RVA 0x000BDE1B.");
            return false;
        }

        CaptionLog("AI6WIN.exe fingerprint matched (x86, ImageBase 0x00400000, PE timestamp 0x47DA398E).");
        return true;
    }
}

bool ApplyBinikuCaptionPatches() noexcept
{
    BYTE* imageBase = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    if (!ValidateGameImage(imageBase))
        return false;

    // First validate every destination before changing any bytes. This avoids
    // leaving the game partially patched when the executable is not the build
    // that the original translation proxy targets.
    bool needsPatch[sizeof(kPatches) / sizeof(kPatches[0])]{};
    SIZE_T toApply = 0;

    for (SIZE_T i = 0; i < sizeof(kPatches) / sizeof(kPatches[0]); ++i)
    {
        const PatchSpec& patch = kPatches[i];
        BYTE* address = imageBase + patch.rva;
        const PatchState state = InspectPatch(address, patch);

        if (state == PatchState::Unknown)
        {
            char message[320]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "ERROR: '%s' target at RVA 0x%08lX does not match the expected Japanese or translated bytes. No patches applied.",
                patch.name, static_cast<unsigned long>(patch.rva));
            CaptionLog(message);
            return false;
        }

        needsPatch[i] = (state == PatchState::Original);
        if (needsPatch[i])
            ++toApply;

        char message[192]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "%s: %s at RVA 0x%08lX.",
            patch.name,
            state == PatchState::AlreadyTranslated ? "already translated" : "original Japanese bytes verified",
            static_cast<unsigned long>(patch.rva));
        CaptionLog(message);
    }

    if (toApply == 0)
    {
        CaptionLog("All four inspection captions were already translated. Nothing to change.");
        return true;
    }

    const PatchSpec* applied[sizeof(kPatches) / sizeof(kPatches[0])]{};
    SIZE_T appliedCount = 0;

    for (SIZE_T i = 0; i < sizeof(kPatches) / sizeof(kPatches[0]); ++i)
    {
        if (!needsPatch[i])
            continue;

        const PatchSpec& patch = kPatches[i];
        BYTE* address = imageBase + patch.rva;
        DWORD oldProtection = 0;
        if (!WritePatch(address, patch, oldProtection))
        {
            char message[256]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "ERROR: failed to apply '%s' (Win32 error %lu). Rolling back earlier caption writes.",
                patch.name, static_cast<unsigned long>(GetLastError()));
            CaptionLog(message);
            RollBack(imageBase, applied, appliedCount);
            return false;
        }

        applied[appliedCount++] = &patch;
        char message[192]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "Applied '%s' (%llu bytes) at RVA 0x%08lX.",
            patch.name,
            static_cast<unsigned long long>(patch.size),
            static_cast<unsigned long>(patch.rva));
        CaptionLog(message);
    }

    CaptionLog("SUCCESS: all four Biniku no Kaori Inspection Mode caption translations are active.");
    return true;
}
