#include "BinikuConfig.h"

#include <cwchar>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <utility>

namespace biniku
{
    namespace
    {
        constexpr wchar_t kMutexName[] = L"Local\\BinikuKeyboard_ControlsIniMutex";

        std::wstring ReadString(
            const wchar_t* section,
            const wchar_t* key,
            const wchar_t* fallback,
            const std::wstring& path)
        {
            wchar_t buffer[512]{};
            GetPrivateProfileStringW(section, key, fallback, buffer,
                static_cast<DWORD>(_countof(buffer)), path.c_str());
            return buffer;
        }

        int ReadInt(
            const wchar_t* section,
            const wchar_t* key,
            int fallback,
            const std::wstring& path)
        {
            const std::wstring value = ReadString(section, key, L"", path);
            if (value.empty())
                return fallback;

            wchar_t* end = nullptr;
            errno = 0;
            const long parsed = wcstol(value.c_str(), &end, 10);
            if (errno != 0 || end == value.c_str() || *end != L'\0' ||
                parsed < static_cast<long>(INT_MIN) || parsed > static_cast<long>(INT_MAX))
            {
                return fallback;
            }
            return static_cast<int>(parsed);
        }

        bool WriteValue(const std::wstring& path, const wchar_t* section,
            const wchar_t* key, const std::wstring& value)
        {
            return WritePrivateProfileStringW(section, key, value.c_str(), path.c_str()) != FALSE;
        }

        bool WriteAllUnlocked(const std::wstring& path, const Settings& settings)
        {
            const wchar_t* enabled = settings.enabled ? L"1" : L"0";
            const std::wstring left = std::to_wstring(settings.leftX);
            const std::wstring center = std::to_wstring(settings.centerX);
            const std::wstring right = std::to_wstring(settings.rightX);
            const std::wstring mouseY = std::to_wstring(settings.mouseY);
            const std::wstring press = std::to_wstring(settings.turnPressMs);
            const std::wstring gap = std::to_wstring(settings.turnGapMs);
            const wchar_t* mouseClickTakeover = settings.mouseClickTakeover ? L"1" : L"0";
            const wchar_t* safeApproach = settings.safeApproach ? L"1" : L"0";
            const std::wstring forwardStep = std::to_wstring(settings.forwardStepMs);
            const wchar_t* safeRotation = settings.safeRotation ? L"1" : L"0";
            const std::wstring rotationStep = std::to_wstring(settings.rotationStepMs);

            bool ok = true;
            ok = WriteValue(path, L"General", L"Enabled", enabled) && ok;
            ok = WriteValue(path, L"Game", L"WindowTitle", settings.windowTitle) && ok;
            ok = WriteValue(path, L"Input", L"LeftX", left) && ok;
            ok = WriteValue(path, L"Input", L"CenterX", center) && ok;
            ok = WriteValue(path, L"Input", L"RightX", right) && ok;
            ok = WriteValue(path, L"Input", L"MouseY", mouseY) && ok;
            ok = WriteValue(path, L"Input", L"MouseClickTakeover", mouseClickTakeover) && ok;
            ok = WriteValue(path, L"Approach", L"SafeApproach", safeApproach) && ok;
            ok = WriteValue(path, L"Approach", L"ForwardStepMs", forwardStep) && ok;
            ok = WriteValue(path, L"Approach", L"SafeRotation", safeRotation) && ok;
            ok = WriteValue(path, L"Approach", L"RotationStepMs", rotationStep) && ok;
            ok = WriteValue(path, L"Turn", L"PressMs", press) && ok;
            ok = WriteValue(path, L"Turn", L"GapMs", gap) && ok;
            WritePrivateProfileStringW(nullptr, nullptr, nullptr, path.c_str());
            return ok;
        }
    }

    ConfigMutexGuard::ConfigMutexGuard() noexcept
    {
        m_mutex = CreateMutexW(nullptr, FALSE, kMutexName);
        if (!m_mutex)
            return;

        const DWORD wait = WaitForSingleObject(m_mutex, 3000);
        m_acquired = (wait == WAIT_OBJECT_0 || wait == WAIT_ABANDONED);
    }

    ConfigMutexGuard::~ConfigMutexGuard()
    {
        if (m_mutex)
        {
            if (m_acquired)
                ReleaseMutex(m_mutex);
            CloseHandle(m_mutex);
        }
    }

    std::wstring GetModuleDirectory(HMODULE module)
    {
        wchar_t path[MAX_PATH]{};
        const DWORD length = GetModuleFileNameW(module, path, _countof(path));
        if (length == 0 || length >= _countof(path))
            return L".";

        std::wstring result(path, length);
        const size_t slash = result.find_last_of(L"\\/");
        if (slash == std::wstring::npos)
            return L".";
        result.resize(slash + 1);
        return result;
    }

    std::wstring CombinePath(const std::wstring& directory, const wchar_t* filename)
    {
        std::wstring result = directory;
        if (!result.empty() && result.back() != L'\\' && result.back() != L'/')
            result.push_back(L'\\');
        result += filename;
        return result;
    }

    bool IsValidSettings(const Settings& settings, std::wstring* error)
    {
        auto fail = [error](const wchar_t* message)
        {
            if (error)
                *error = message;
            return false;
        };

        if (settings.windowTitle.empty())
            return fail(L"Enter part of the game's window title.");
        if (settings.leftX < 0 || settings.leftX > 799)
            return fail(L"Left X must be between 0 and 799.");
        if (settings.centerX < 0 || settings.centerX > 799)
            return fail(L"Center X must be between 0 and 799.");
        if (settings.rightX < 0 || settings.rightX > 799)
            return fail(L"Right X must be between 0 and 799.");
        if (settings.mouseY < 0 || settings.mouseY > 599)
            return fail(L"Mouse Y must be between 0 and 599.");
        if (!(settings.leftX < settings.centerX && settings.centerX < settings.rightX))
            return fail(L"X positions must be ordered: Left X < Center X < Right X.");
        if (settings.turnPressMs < 20 || settings.turnPressMs > 500)
            return fail(L"S press duration must be between 20 and 500 ms.");
        if (settings.turnGapMs < 100 || settings.turnGapMs > 2000)
            return fail(L"S rotation gap must be between 100 and 2000 ms.");
        if (settings.forwardStepMs < 25 || settings.forwardStepMs > 1000)
            return fail(L"Forward step duration must be between 25 and 1000 ms.");
        if (settings.rotationStepMs < 20 || settings.rotationStepMs > 500)
            return fail(L"A/D rotation pulse duration must be between 20 and 500 ms.");
        return true;
    }

    bool LoadSettings(const std::wstring& iniPath, Settings& settings, std::wstring* error)
    {
        ConfigMutexGuard lock;
        if (!lock.Acquired())
        {
            if (error)
                *error = L"Could not lock controls.ini for reading.";
            return false;
        }

        const DWORD attributes = GetFileAttributesW(iniPath.c_str());
        if (attributes == INVALID_FILE_ATTRIBUTES)
        {
            Settings defaults;
            if (!WriteAllUnlocked(iniPath, defaults))
            {
                if (error)
                    *error = L"Could not create controls.ini beside the application.";
                return false;
            }
        }

        Settings loaded;
        loaded.windowTitle = ReadString(L"Game", L"WindowTitle", L"Scent of Seductive Flesh", iniPath);
        loaded.leftX = ReadInt(L"Input", L"LeftX", 100, iniPath);
        loaded.centerX = ReadInt(L"Input", L"CenterX", 400, iniPath);
        loaded.rightX = ReadInt(L"Input", L"RightX", 700, iniPath);
        loaded.mouseY = ReadInt(L"Input", L"MouseY", 300, iniPath);
        loaded.turnPressMs = ReadInt(L"Turn", L"PressMs", 80, iniPath);
        loaded.turnGapMs = ReadInt(L"Turn", L"GapMs", 350, iniPath);
        loaded.enabled = ReadInt(L"General", L"Enabled", 1, iniPath) != 0;
        loaded.mouseClickTakeover = ReadInt(L"Input", L"MouseClickTakeover", 1, iniPath) != 0;
        loaded.safeApproach = ReadInt(L"Approach", L"SafeApproach", 1, iniPath) != 0;
        loaded.forwardStepMs = ReadInt(L"Approach", L"ForwardStepMs", 90, iniPath);
        loaded.safeRotation = ReadInt(L"Approach", L"SafeRotation", 1, iniPath) != 0;
        loaded.rotationStepMs = ReadInt(L"Approach", L"RotationStepMs", 80, iniPath);

        if (loaded.windowTitle.empty())
            loaded.windowTitle = L"Scent of Seductive Flesh";

        // The old v0.3.1 file has no [General] section; Enabled defaults to true.
        // Repair invalid numeric data to safe defaults rather than using bad coordinates.
        if (!IsValidSettings(loaded, nullptr))
        {
            Settings defaults;
            defaults.windowTitle = loaded.windowTitle;
            defaults.enabled = loaded.enabled;
            loaded.leftX = defaults.leftX;
            loaded.centerX = defaults.centerX;
            loaded.rightX = defaults.rightX;
            loaded.mouseY = defaults.mouseY;
            loaded.turnPressMs = defaults.turnPressMs;
            loaded.turnGapMs = defaults.turnGapMs;
            loaded.safeApproach = defaults.safeApproach;
            loaded.forwardStepMs = defaults.forwardStepMs;
            loaded.safeRotation = defaults.safeRotation;
            loaded.rotationStepMs = defaults.rotationStepMs;
        }

        settings = std::move(loaded);
        return true;
    }

    bool SaveSettings(const std::wstring& iniPath, const Settings& settings, std::wstring* error)
    {
        if (!IsValidSettings(settings, error))
            return false;

        ConfigMutexGuard lock;
        if (!lock.Acquired())
        {
            if (error)
                *error = L"Could not lock controls.ini for writing.";
            return false;
        }

        if (!WriteAllUnlocked(iniPath, settings))
        {
            if (error)
                *error = L"Could not save controls.ini.";
            return false;
        }
        return true;
    }

    bool SaveMovementEnabled(const std::wstring& iniPath, bool enabled, std::wstring* error)
    {
        ConfigMutexGuard lock;
        if (!lock.Acquired())
        {
            if (error)
                *error = L"Could not lock controls.ini to update the movement state.";
            return false;
        }

        const wchar_t* value = enabled ? L"1" : L"0";
        if (!WritePrivateProfileStringW(L"General", L"Enabled", value, iniPath.c_str()))
        {
            if (error)
                *error = L"Could not update the movement state in controls.ini.";
            return false;
        }
        WritePrivateProfileStringW(nullptr, nullptr, nullptr, iniPath.c_str());
        return true;
    }

    bool GetFileWriteTime(const std::wstring& path, FILETIME& writeTime) noexcept
    {
        WIN32_FILE_ATTRIBUTE_DATA data{};
        if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data))
            return false;
        writeTime = data.ftLastWriteTime;
        return true;
    }
}
