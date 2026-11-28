#pragma once
#include <Windows.h>
#include <string>

namespace biniku
{
    bool WindowTitleContains(HWND window, const std::wstring& fragment);
    HWND GetForegroundGameWindow(const std::wstring& titleFragment);
    HWND FindGameWindow(const std::wstring& titleFragment);
    bool IsGameWindowFocused(const std::wstring& titleFragment);
}
