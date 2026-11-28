#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace biniku
{
    // Patch AI6WIN.exe's USER32 import table so its own cursor queries can see
    // a virtual screen coordinate while keyboard-generated mouse actions run.
    bool InstallVirtualCursorHooks(HMODULE gameModule) noexcept;

    // Set the virtual cursor to a point in the game's client coordinates.
    bool SetVirtualCursorClientPoint(HWND gameWindow, int clientX, int clientY) noexcept;

    // Configure whether a real physical left-click returns control to the OS cursor.
    void SetPhysicalMouseClickTakeoverEnabled(bool enabled) noexcept;

    // Disable virtual-cursor mode. Returns true if it was active.
    bool DeactivateVirtualCursor() noexcept;
}
