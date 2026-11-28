#define WIN32_LEAN_AND_MEAN
#include <Windows.h>

#include "Logger.h"

#include <cstdio>
#include <cwchar>

namespace
{
    wchar_t g_logPath[MAX_PATH]{};

    void BuildLogPath() noexcept
    {
        wchar_t exePath[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(nullptr, exePath, _countof(exePath));
        if (length == 0 || length >= _countof(exePath))
        {
            wcscpy_s(g_logPath, L"BinikuCaption.log");
            return;
        }

        wchar_t* slash = wcsrchr(exePath, L'\\');
        if (slash == nullptr)
        {
            wcscpy_s(g_logPath, L"BinikuCaption.log");
            return;
        }

        *(slash + 1) = L'\0';
        if (wcscat_s(exePath, L"BinikuCaption.log") == 0)
            wcscpy_s(g_logPath, exePath);
        else
            wcscpy_s(g_logPath, L"BinikuCaption.log");
    }
}

void CaptionLog(const char* message) noexcept
{
    if (g_logPath[0] == L'\0')
        BuildLogPath();

    HANDLE file = CreateFileW(
        g_logPath,
        FILE_APPEND_DATA,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_ALWAYS,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);

    if (file == INVALID_HANDLE_VALUE)
        return;

    SYSTEMTIME now{};
    GetLocalTime(&now);

    char line[1024]{};
    const int count = _snprintf_s(
        line,
        sizeof(line),
        _TRUNCATE,
        "[%04u-%02u-%02u %02u:%02u:%02u.%03u] [PID %lu] [TID %lu] %s\r\n",
        static_cast<unsigned>(now.wYear),
        static_cast<unsigned>(now.wMonth),
        static_cast<unsigned>(now.wDay),
        static_cast<unsigned>(now.wHour),
        static_cast<unsigned>(now.wMinute),
        static_cast<unsigned>(now.wSecond),
        static_cast<unsigned>(now.wMilliseconds),
        static_cast<unsigned long>(GetCurrentProcessId()),
        static_cast<unsigned long>(GetCurrentThreadId()),
        message != nullptr ? message : "");

    if (count > 0)
    {
        DWORD written = 0;
        WriteFile(file, line, static_cast<DWORD>(count), &written, nullptr);
    }

    CloseHandle(file);
}
