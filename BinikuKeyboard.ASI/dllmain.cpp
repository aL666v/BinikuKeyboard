#include "Runtime.h"
#include "Logger.h"

#include <Windows.h>

namespace
{
    HMODULE g_instance = nullptr;
    volatile LONG g_initialized = 0;
}

// Ultimate ASI Loader calls this exact export after loading the plugin.
// Keep all thread creation and initialization outside DllMain.
extern "C" void __cdecl InitializeASI(void)
{
    if (InterlockedCompareExchange(&g_initialized, 1, 0) != 0)
        return;

    PluginLog("InitializeASI called. BinikuKeyboard v0.4-dev7 starting.");
    StartBinikuKeyboardRuntime(g_instance);
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    UNREFERENCED_PARAMETER(reserved);
    if (reason == DLL_PROCESS_ATTACH)
    {
        g_instance = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}
