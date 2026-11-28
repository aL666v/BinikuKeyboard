#include "WindowUtil.h"

#include <array>

namespace biniku
{
    namespace
    {
        bool ContainsIgnoreCase(const std::wstring& text, const std::wstring& fragment)
        {
            if (fragment.empty() || text.size() < fragment.size())
                return false;

            const int fragmentLength = static_cast<int>(fragment.size());
            for (size_t i = 0; i + fragment.size() <= text.size(); ++i)
            {
                if (CompareStringOrdinal(text.data() + i, fragmentLength,
                    fragment.data(), fragmentLength, TRUE) == CSTR_EQUAL)
                {
                    return true;
                }
            }
            return false;
        }

        struct EnumContext
        {
            const std::wstring* title = nullptr;
            HWND found = nullptr;
        };

        BOOL CALLBACK EnumWindowsProc(HWND window, LPARAM parameter)
        {
            auto* context = reinterpret_cast<EnumContext*>(parameter);
            if (!context || !context->title)
                return TRUE;

            wchar_t title[512]{};
            const int length = GetWindowTextW(window, title, static_cast<int>(_countof(title)));
            if (length > 0 && ContainsIgnoreCase(title, *context->title))
            {
                context->found = window;
                return FALSE;
            }
            return TRUE;
        }
    }

    bool WindowTitleContains(HWND window, const std::wstring& fragment)
    {
        if (!window || fragment.empty())
            return false;

        wchar_t title[512]{};
        const int length = GetWindowTextW(window, title, static_cast<int>(_countof(title)));
        return length > 0 && ContainsIgnoreCase(title, fragment);
    }

    HWND GetForegroundGameWindow(const std::wstring& titleFragment)
    {
        HWND foreground = GetForegroundWindow();
        return WindowTitleContains(foreground, titleFragment) ? foreground : nullptr;
    }

    HWND FindGameWindow(const std::wstring& titleFragment)
    {
        if (titleFragment.empty())
            return nullptr;

        EnumContext context;
        context.title = &titleFragment;
        EnumWindows(EnumWindowsProc, reinterpret_cast<LPARAM>(&context));
        return context.found;
    }

    bool IsGameWindowFocused(const std::wstring& titleFragment)
    {
        return GetForegroundGameWindow(titleFragment) != nullptr;
    }
}
