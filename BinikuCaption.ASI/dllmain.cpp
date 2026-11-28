#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include "CaptionPatches.h"
#include "Logger.h"

namespace
{
    volatile LONG g_initialized = 0;
}

// Ultimate ASI Loader calls this export after loading the plugin.
// Keep the loader lock path in DllMain intentionally minimal.
extern "C" void __cdecl InitializeASI(void)
{
    if (InterlockedCompareExchange(&g_initialized, 1, 0) != 0)
        return;

    CaptionLog("InitializeASI called. BinikuCaption ASI v0.1-dev starting.");
    ApplyBinikuCaptionPatches();
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    UNREFERENCED_PARAMETER(reserved);
    if (reason == DLL_PROCESS_ATTACH)
        DisableThreadLibraryCalls(instance);
    return TRUE;
}
