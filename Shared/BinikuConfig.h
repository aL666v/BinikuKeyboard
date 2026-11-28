#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <string>

namespace biniku
{
    struct Settings
    {
        std::wstring windowTitle = L"Scent of Seductive Flesh";
        int leftX = 100;
        int centerX = 400;
        int rightX = 700;
        int mouseY = 300;
        int turnPressMs = 80;
        int turnGapMs = 350;
        bool enabled = true;
        bool mouseClickTakeover = true;
        // Cautious approach: one short forward pulse per W press, then stop.
        // This does not detect hotspot geometry; it creates manual check-points.
        bool safeApproach = true;
        int forwardStepMs = 90;
        // Cautious rotation: one timed 90-degree A/D pulse per key press.
        // The game still performs its native rotation; this only limits hold time.
        bool safeRotation = true;
        int rotationStepMs = 80;
    };

    // Both the ASI and the GUI use this named mutex when touching controls.ini.
    class ConfigMutexGuard
    {
    public:
        ConfigMutexGuard() noexcept;
        ~ConfigMutexGuard();
        ConfigMutexGuard(const ConfigMutexGuard&) = delete;
        ConfigMutexGuard& operator=(const ConfigMutexGuard&) = delete;
        bool Acquired() const noexcept { return m_acquired; }

    private:
        HANDLE m_mutex = nullptr;
        bool m_acquired = false;
    };

    std::wstring GetModuleDirectory(HMODULE module);
    std::wstring CombinePath(const std::wstring& directory, const wchar_t* filename);

    bool LoadSettings(const std::wstring& iniPath, Settings& settings, std::wstring* error = nullptr);
    bool SaveSettings(const std::wstring& iniPath, const Settings& settings, std::wstring* error = nullptr);
    bool SaveMovementEnabled(const std::wstring& iniPath, bool enabled, std::wstring* error = nullptr);
    bool GetFileWriteTime(const std::wstring& path, FILETIME& writeTime) noexcept;
    bool IsValidSettings(const Settings& settings, std::wstring* error = nullptr);
}
