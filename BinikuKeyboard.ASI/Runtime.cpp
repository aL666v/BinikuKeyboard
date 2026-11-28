#include "Runtime.h"

#include "Logger.h"
#include "../Shared/BinikuConfig.h"
#include "../Shared/WindowUtil.h"
#include "VirtualCursor.h"

#include <Windows.h>
#include <process.h>
#include <string>

namespace
{
    enum class Key : unsigned char { W, A, D, S };
    enum class Movement { None, Forward, Left, Right, Turn };
    enum class TurnPhase { Idle, FirstPress, Gap, SecondPress };

    struct PhysicalKeys
    {
        bool w = false;
        bool a = false;
        bool d = false;
        bool s = false;
        bool f8 = false;
        bool f12 = false;
        bool physicalLeftMouse = false;
    };

    struct RuntimeState
    {
        biniku::Settings settings;
        bool movementEnabled = true;
        bool wKeyDown = false;
        bool aKeyDown = false;
        bool dKeyDown = false;
        bool sKeyDown = false;
        bool mouseButtonDown = false;
        HWND mouseTargetWindow = nullptr;
        int mouseTargetX = 0;
        int mouseTargetY = 0;
        bool cancelSequence = false;
        bool actionBusy = false;
        Movement currentMovement = Movement::None;
        TurnPhase turnPhase = TurnPhase::Idle;
        ULONGLONG phaseDeadline = 0;
        FILETIME configWriteTime{};
        bool forwardStepPending = false;
        ULONGLONG forwardStepDeadline = 0;
        bool rotationStepPending = false;
        ULONGLONG rotationStepDeadline = 0;
    };

    std::wstring g_configPath;
    volatile LONG g_runtimeStarted = 0;

    bool IsKeyPhysicallyDown(int virtualKey) noexcept
    {
        // Only the high bit is used: it represents the key's current physical
        // down state. The low bit has process-global historical semantics and
        // is deliberately not used for edge detection.
        return (GetAsyncKeyState(virtualKey) & 0x8000) != 0;
    }

    PhysicalKeys ReadPhysicalKeys() noexcept
    {
        PhysicalKeys keys;
        keys.w = IsKeyPhysicallyDown('W');
        keys.a = IsKeyPhysicallyDown('A');
        keys.d = IsKeyPhysicallyDown('D');
        keys.s = IsKeyPhysicallyDown('S');
        keys.f8 = IsKeyPhysicallyDown(VK_F8);
        keys.f12 = IsKeyPhysicallyDown(VK_F12);
        keys.physicalLeftMouse = IsKeyPhysicallyDown(VK_LBUTTON);
        return keys;
    }

    // Experimental no-desktop-cursor backend.
    // Coordinates are delivered in WM_MOUSEMOVE / WM_LBUTTON* lParam values.
    // This queues messages for the game window; it does not move the Windows cursor.
    LPARAM MakeClientPoint(int x, int y) noexcept
    {
        return MAKELPARAM(static_cast<WORD>(x), static_cast<WORD>(y));
    }

    bool PostMouseMove(HWND gameWindow, int x, int y, bool buttonDown)
    {
        if (!gameWindow || !IsWindow(gameWindow))
            return false;

        RECT client{};
        if (!GetClientRect(gameWindow, &client))
            return false;
        if (x < 0 || y < 0 || x >= client.right || y >= client.bottom)
        {
            PluginLog("Configured mouse coordinate is outside the game client area; window message skipped.");
            return false;
        }

        SetLastError(ERROR_SUCCESS);
        const BOOL posted = PostMessageW(gameWindow, WM_MOUSEMOVE,
            buttonDown ? MK_LBUTTON : 0, MakeClientPoint(x, y));
        if (!posted)
        {
            char message[192]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "PostMessage WM_MOUSEMOVE failed (GetLastError=%lu).",
                static_cast<unsigned long>(GetLastError()));
            PluginLog(message);
            return false;
        }
        return true;
    }

    bool PostLeftButton(HWND gameWindow, bool down, int x, int y)
    {
        if (!gameWindow || !IsWindow(gameWindow))
            return false;

        const UINT messageId = down ? WM_LBUTTONDOWN : WM_LBUTTONUP;
        const WPARAM buttonState = down ? MK_LBUTTON : 0;
        SetLastError(ERROR_SUCCESS);
        const BOOL posted = PostMessageW(gameWindow, messageId,
            buttonState, MakeClientPoint(x, y));
        if (!posted)
        {
            char message[192]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "PostMessage WM_LBUTTON%s failed (GetLastError=%lu).",
                down ? "DOWN" : "UP", static_cast<unsigned long>(GetLastError()));
            PluginLog(message);
            return false;
        }
        return true;
    }

    bool QueueMouseButtonDown(HWND gameWindow, int x, int y)
    {
        // Provide the same coordinates through AI6WIN's own GetCursorPos calls
        // as well as its window-message queue. The API shim keeps the desktop
        // cursor untouched while the keyboard-controlled virtual cursor is active.
        if (!biniku::SetVirtualCursorClientPoint(gameWindow, x, y))
        {
            PluginLog("Could not update AI6WIN's virtual cursor position; mouse action was not queued.");
            return false;
        }

        // Preserve message order: update the game's client coordinate first,
        // then deliver the button-down at that coordinate.
        if (!PostMouseMove(gameWindow, x, y, false))
            return false;
        return PostLeftButton(gameWindow, true, x, y);
    }

    bool CanMove(const RuntimeState& state)
    {
        return state.movementEnabled &&
            biniku::IsGameWindowFocused(state.settings.windowTitle);
    }

    void ReleaseMouse(RuntimeState& state)
    {
        if (state.mouseButtonDown && state.mouseTargetWindow && IsWindow(state.mouseTargetWindow))
        {
            if (PostLeftButton(state.mouseTargetWindow, false,
                state.mouseTargetX, state.mouseTargetY))
            {
                PluginLog("Queued game-window WM_LBUTTONUP; desktop cursor was not moved.");
            }
        }
        state.mouseButtonDown = false;
        state.currentMovement = Movement::None;
        state.mouseTargetWindow = nullptr;
        state.forwardStepPending = false;
        state.rotationStepPending = false;
    }

    void CancelActiveInput(RuntimeState& state)
    {
        state.cancelSequence = true;
        state.forwardStepPending = false;
        state.rotationStepPending = false;
        ReleaseMouse(state);
        // Cancel an in-progress S sequence immediately rather than allowing a
        // second pulse to fire after F8/F12 or focus loss.
        state.turnPhase = TurnPhase::Idle;
        state.actionBusy = false;
        biniku::DeactivateVirtualCursor();
    }

    void StartHeldMovement(RuntimeState& state, Movement direction, ULONGLONG now)
    {
        if (!CanMove(state) || state.actionBusy)
            return;

        // Match the AHK prototype: the most recently pressed direction owns
        // the single simulated left mouse button.
        ReleaseMouse(state);

        int targetX = state.settings.centerX;
        if (direction == Movement::Left)
            targetX = state.settings.leftX;
        else if (direction == Movement::Right)
            targetX = state.settings.rightX;
        else if (direction != Movement::Forward)
            return;

        const HWND gameWindow = biniku::GetForegroundGameWindow(state.settings.windowTitle);
        if (!gameWindow || !QueueMouseButtonDown(gameWindow, targetX, state.settings.mouseY))
            return;

        state.mouseButtonDown = true;
        state.currentMovement = direction;
        state.mouseTargetWindow = gameWindow;
        state.mouseTargetX = targetX;
        state.mouseTargetY = state.settings.mouseY;
        if (direction == Movement::Forward && state.settings.safeApproach)
        {
            state.forwardStepPending = true;
            state.forwardStepDeadline = now +
                static_cast<ULONGLONG>(state.settings.forwardStepMs);
            char message[192]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "Safe approach: W step started (%d ms); it will stop automatically and require a fresh W press.",
                state.settings.forwardStepMs);
            PluginLog(message);
        }
        else if ((direction == Movement::Left || direction == Movement::Right) &&
            state.settings.safeRotation)
        {
            state.rotationStepPending = true;
            state.rotationStepDeadline = now +
                static_cast<ULONGLONG>(state.settings.rotationStepMs);
            const char* keyName = direction == Movement::Left ? "A" : "D";
            const char* sideName = direction == Movement::Left ? "left" : "right";
            char message[224]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "Safe rotation: %s started one %s 90-degree pulse (%d ms); it will auto-release and require a fresh %s press.",
                keyName, sideName, state.settings.rotationStepMs, keyName);
            PluginLog(message);
        }
        else
        {
            PluginLog("Queued game-window mouse down for held movement; desktop cursor was not moved.");
        }
    }

    void BeginTurnPulse(RuntimeState& state, bool secondPulse, ULONGLONG now)
    {
        if (!CanMove(state))
        {
            state.turnPhase = TurnPhase::Idle;
            state.actionBusy = false;
            PluginLog("S sequence canceled: game focus was lost or movement is disabled.");
            return;
        }

        ReleaseMouse(state);
        const HWND gameWindow = biniku::GetForegroundGameWindow(state.settings.windowTitle);
        if (!gameWindow || !QueueMouseButtonDown(gameWindow,
            state.settings.rightX, state.settings.mouseY))
        {
            state.turnPhase = TurnPhase::Idle;
            state.actionBusy = false;
            PluginLog(secondPulse ? "S sequence canceled: second pulse could not be queued." :
                "S sequence canceled: first pulse could not be queued.");
            return;
        }

        state.mouseButtonDown = true;
        state.currentMovement = Movement::Turn;
        state.mouseTargetWindow = gameWindow;
        state.mouseTargetX = state.settings.rightX;
        state.mouseTargetY = state.settings.mouseY;
        state.turnPhase = secondPulse ? TurnPhase::SecondPress : TurnPhase::FirstPress;
        state.phaseDeadline = now + static_cast<ULONGLONG>(state.settings.turnPressMs);
        PluginLog(secondPulse ? "S sequence: second right-turn pulse started." :
            "S sequence: first right-turn pulse started.");
    }

    void StartTurnAround(RuntimeState& state, ULONGLONG now)
    {
        if (!CanMove(state))
        {
            PluginLog("S ignored: movement is disabled or the game window is not focused.");
            return;
        }
        if (state.actionBusy)
        {
            PluginLog("S ignored: another movement/turn action is already active.");
            return;
        }

        state.actionBusy = true;
        state.cancelSequence = false;
        ReleaseMouse(state);
        BeginTurnPulse(state, false, now);
    }

    void HandleMovementKeyDown(RuntimeState& state, Key key, ULONGLONG now)
    {
        bool* held = nullptr;
        Movement movement = Movement::None;
        const char* keyName = "?";

        switch (key)
        {
        case Key::W: held = &state.wKeyDown; movement = Movement::Forward; keyName = "W"; break;
        case Key::A: held = &state.aKeyDown; movement = Movement::Left; keyName = "A"; break;
        case Key::D: held = &state.dKeyDown; movement = Movement::Right; keyName = "D"; break;
        case Key::S:
            if (state.sKeyDown)
                return;
            state.sKeyDown = true;
            PluginLog("Input detected: S down; starting 180-degree turn sequence.");
            StartTurnAround(state, now);
            return;
        }

        if (!held || *held)
            return;
        *held = true;

        char message[96]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "Input detected: %s down while the game window is focused.", keyName);
        PluginLog(message);
        StartHeldMovement(state, movement, now);
    }

    void HandleMovementKeyUp(RuntimeState& state, Key key)
    {
        const char* keyName = "?";
        bool wasHeld = false;

        switch (key)
        {
        case Key::W:
            wasHeld = state.wKeyDown;
            state.wKeyDown = false;
            state.forwardStepPending = false;
            if (state.currentMovement == Movement::Forward)
                ReleaseMouse(state);
            keyName = "W";
            break;
        case Key::A:
            wasHeld = state.aKeyDown;
            state.aKeyDown = false;
            if (state.currentMovement == Movement::Left)
            {
                const bool cautiousPulse = state.rotationStepPending;
                ReleaseMouse(state);
                if (cautiousPulse)
                    PluginLog("Safe rotation: A released early; left mouse pulse stopped before its configured timeout.");
            }
            keyName = "A";
            break;
        case Key::D:
            wasHeld = state.dKeyDown;
            state.dKeyDown = false;
            if (state.currentMovement == Movement::Right)
            {
                const bool cautiousPulse = state.rotationStepPending;
                ReleaseMouse(state);
                if (cautiousPulse)
                    PluginLog("Safe rotation: D released early; right mouse pulse stopped before its configured timeout.");
            }
            keyName = "D";
            break;
        case Key::S:
            wasHeld = state.sKeyDown;
            state.sKeyDown = false;
            keyName = "S";
            break;
        }

        if (wasHeld)
        {
            char message[96]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE, "Input detected: %s up.", keyName);
            PluginLog(message);
            if (key == Key::S && state.turnPhase != TurnPhase::Idle)
                PluginLog("S key released; the queued two-pulse turn sequence continues unless canceled by F8, F12, or focus loss.");
        }
    }

    void PersistEnabled(RuntimeState& state)
    {
        std::wstring error;
        if (!biniku::SaveMovementEnabled(g_configPath, state.movementEnabled, &error))
            PluginLog("Could not persist the movement enabled state to controls.ini.");
        biniku::GetFileWriteTime(g_configPath, state.configWriteTime);
    }

    void HandleF8(RuntimeState& state)
    {
        PluginLog("F8 key-down detected.");
        state.movementEnabled = !state.movementEnabled;
        if (!state.movementEnabled)
        {
            CancelActiveInput(state);
            PluginLog("F8 action completed — movement disabled; synthetic mouse button released; pending S/forward/rotation-step actions canceled.");
        }
        else
        {
            PluginLog("F8 action completed — movement re-enabled. Press W/A/D/S again to start a fresh action.");
        }
        PersistEnabled(state);
    }

    void HandleF12(RuntimeState& state)
    {
        PluginLog("F12 key-down detected.");
        state.movementEnabled = false;
        CancelActiveInput(state);
        PersistEnabled(state);
        PluginLog("F12 action completed — emergency stop latched; movement disabled; synthetic mouse button released; pending S/forward/rotation-step actions canceled. Press F8 to re-enable.");
    }

    void TickTurnSequence(RuntimeState& state, ULONGLONG now)
    {
        if (state.turnPhase == TurnPhase::Idle)
            return;

        if (state.turnPhase == TurnPhase::FirstPress && now >= state.phaseDeadline)
        {
            ReleaseMouse(state);
            if (!CanMove(state))
            {
                state.turnPhase = TurnPhase::Idle;
                state.actionBusy = false;
                PluginLog("S sequence canceled after first pulse: game focus was lost or movement was disabled.");
                return;
            }
            state.turnPhase = TurnPhase::Gap;
            state.phaseDeadline = now + static_cast<ULONGLONG>(state.settings.turnGapMs);
            char message[160]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "S sequence: first pulse released; %d ms inter-turn gap started.",
                state.settings.turnGapMs);
            PluginLog(message);
            return;
        }

        if (state.turnPhase == TurnPhase::Gap && now >= state.phaseDeadline)
        {
            if (CanMove(state) && !state.cancelSequence)
            {
                PluginLog("S sequence: inter-turn gap completed; starting second pulse.");
                BeginTurnPulse(state, true, now);
            }
            else
            {
                state.turnPhase = TurnPhase::Idle;
                state.actionBusy = false;
                PluginLog("S sequence canceled during the inter-turn gap.");
            }
            return;
        }

        if (state.turnPhase == TurnPhase::SecondPress && now >= state.phaseDeadline)
        {
            ReleaseMouse(state);
            state.turnPhase = TurnPhase::Idle;
            state.actionBusy = false;
            PluginLog("S sequence: second pulse released; 180-degree turn sequence completed.");
        }
    }

    void TickSafeForwardStep(RuntimeState& state, ULONGLONG now)
    {
        if (!state.forwardStepPending || now < state.forwardStepDeadline)
            return;

        state.forwardStepPending = false;
        if (state.currentMovement == Movement::Forward && state.mouseButtonDown)
        {
            ReleaseMouse(state);
            PluginLog("Safe approach: forward step ended and mouse button released. Release W, assess the scene, then press W again for another step.");
        }
    }

    void TickSafeRotationStep(RuntimeState& state, ULONGLONG now)
    {
        if (!state.rotationStepPending || now < state.rotationStepDeadline)
            return;

        state.rotationStepPending = false;
        if (state.mouseButtonDown &&
            (state.currentMovement == Movement::Left || state.currentMovement == Movement::Right))
        {
            const bool wasLeft = state.currentMovement == Movement::Left;
            ReleaseMouse(state);
            PluginLog(wasLeft
                ? "Safe rotation: left 90-degree pulse ended and mouse button released. Release A before pressing it again for another turn."
                : "Safe rotation: right 90-degree pulse ended and mouse button released. Release D before pressing it again for another turn.");
        }
    }

    void ApplyReloadedSettings(RuntimeState& state, const biniku::Settings& loaded)
    {
        const bool wasEnabled = state.movementEnabled;
        const bool wasSafeApproach = state.settings.safeApproach;
        const int oldForwardStepMs = state.settings.forwardStepMs;
        const bool wasSafeRotation = state.settings.safeRotation;
        const int oldRotationStepMs = state.settings.rotationStepMs;
        state.settings = loaded;
        state.movementEnabled = loaded.enabled;
        biniku::SetPhysicalMouseClickTakeoverEnabled(loaded.mouseClickTakeover);

        if (wasEnabled && !state.movementEnabled)
        {
            CancelActiveInput(state);
        }
        else if (!loaded.safeApproach)
        {
            state.forwardStepPending = false;
        }
        else if (state.mouseButtonDown && state.currentMovement == Movement::Forward &&
            (!wasSafeApproach || oldForwardStepMs != loaded.forwardStepMs || !state.forwardStepPending))
        {
            state.forwardStepPending = true;
            state.forwardStepDeadline = GetTickCount64() +
                static_cast<ULONGLONG>(loaded.forwardStepMs);
            PluginLog("Safe approach setting changed while walking; a new timed forward-step release has been scheduled.");
        }

        if (!loaded.safeRotation)
        {
            state.rotationStepPending = false;
        }
        else if (state.mouseButtonDown &&
            (state.currentMovement == Movement::Left || state.currentMovement == Movement::Right) &&
            (!wasSafeRotation || oldRotationStepMs != loaded.rotationStepMs || !state.rotationStepPending))
        {
            state.rotationStepPending = true;
            state.rotationStepDeadline = GetTickCount64() +
                static_cast<ULONGLONG>(loaded.rotationStepMs);
            PluginLog("Cautious rotation setting changed during A/D movement; a timed rotation release has been scheduled.");
        }

        PluginLog("controls.ini reloaded.");
    }

    void ReloadSettingsIfChanged(RuntimeState& state, ULONGLONG now, ULONGLONG& nextCheck)
    {
        if (now < nextCheck)
            return;
        nextCheck = now + 250;

        FILETIME writeTime{};
        if (!biniku::GetFileWriteTime(g_configPath, writeTime))
            return;
        if (CompareFileTime(&writeTime, &state.configWriteTime) == 0)
            return;

        biniku::Settings loaded;
        std::wstring error;
        if (biniku::LoadSettings(g_configPath, loaded, &error))
        {
            state.configWriteTime = writeTime;
            ApplyReloadedSettings(state, loaded);
        }
        else
        {
            PluginLog("Could not reload controls.ini; keeping the previous settings.");
        }
    }

    std::wstring GetWindowTitleText(HWND window)
    {
        wchar_t title[512]{};
        if (window)
            GetWindowTextW(window, title, static_cast<int>(_countof(title)));
        return title;
    }

    std::string ToUtf8ForLog(const std::wstring& value)
    {
        if (value.empty())
            return "(untitled)";
        const int required = WideCharToMultiByte(CP_UTF8, 0, value.c_str(),
            static_cast<int>(value.size()), nullptr, 0, nullptr, nullptr);
        if (required <= 0)
            return "(title conversion failed)";
        std::string result(static_cast<size_t>(required), '\0');
        WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()),
            result.data(), required, nullptr, nullptr);
        return result;
    }

    void LogFocusChange(bool focused, const std::wstring& configuredTitle)
    {
        const std::wstring foregroundTitle = GetWindowTitleText(GetForegroundWindow());
        const std::string foregroundUtf8 = ToUtf8ForLog(foregroundTitle);
        const std::string configuredUtf8 = ToUtf8ForLog(configuredTitle);
        char message[1200]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "%s Foreground title: '%s'; configured title fragment: '%s'.",
            focused ? "Game focus acquired." : "Game focus lost or title mismatch.",
            foregroundUtf8.c_str(), configuredUtf8.c_str());
        PluginLog(message);
    }

    void LogWindowDetection(const std::wstring& title)
    {
        const HWND match = biniku::FindGameWindow(title);
        const std::string configuredUtf8 = ToUtf8ForLog(title);
        if (match)
        {
            const std::string actualUtf8 = ToUtf8ForLog(GetWindowTitleText(match));
            char message[1200]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "Configured game-window match found: '%s' (fragment: '%s').",
                actualUtf8.c_str(), configuredUtf8.c_str());
            PluginLog(message);
        }
        else
        {
            char message[1200]{};
            _snprintf_s(message, sizeof(message), _TRUNCATE,
                "No top-level window currently matches title fragment '%s'; detection will continue.",
                configuredUtf8.c_str());
            PluginLog(message);
        }
    }

    void LogIgnoredInput(const char* keyName, const std::wstring& configuredTitle)
    {
        const std::string foregroundUtf8 = ToUtf8ForLog(GetWindowTitleText(GetForegroundWindow()));
        const std::string configuredUtf8 = ToUtf8ForLog(configuredTitle);
        char message[1200]{};
        _snprintf_s(message, sizeof(message), _TRUNCATE,
            "Detected %s key down, but foreground title '%s' does not match configured fragment '%s'; ignored.",
            keyName, foregroundUtf8.c_str(), configuredUtf8.c_str());
        PluginLog(message);
    }

    void ProcessKeyboard(RuntimeState& state, const PhysicalKeys& current,
        PhysicalKeys& previous, bool gameFocused, ULONGLONG now)
    {
        // A physical left-click deliberately hands control back to the real mouse.
        // Physical cursor movement alone no longer exits virtual-cursor mode.
        if (gameFocused && state.settings.mouseClickTakeover &&
            current.physicalLeftMouse && !previous.physicalLeftMouse)
        {
            const bool virtualWasActive = biniku::DeactivateVirtualCursor();
            if (virtualWasActive || state.mouseButtonDown)
            {
                CancelActiveInput(state);
                PluginLog("Physical left-click detected; keyboard-held input released and native mouse control restored.");
            }
        }

        // F8 and F12 remain global, matching the AHK prototype.
        if (current.f8 && !previous.f8)
            HandleF8(state);
        if (current.f12 && !previous.f12)
            HandleF12(state);

        // Key-up is handled regardless of focus so a movement started in the
        // game is always released even if the player releases the key after Alt+Tab.
        if (!current.w && previous.w) HandleMovementKeyUp(state, Key::W);
        if (!current.a && previous.a) HandleMovementKeyUp(state, Key::A);
        if (!current.d && previous.d) HandleMovementKeyUp(state, Key::D);
        if (!current.s && previous.s) HandleMovementKeyUp(state, Key::S);

        // Only new movement key-down edges while the configured game window is
        // foreground can start actions. Keys held before focus is acquired do
        // not unexpectedly start moving when the player returns to the game.
        if (gameFocused)
        {
            if (current.w && !previous.w) HandleMovementKeyDown(state, Key::W, now);
            if (current.a && !previous.a) HandleMovementKeyDown(state, Key::A, now);
            if (current.d && !previous.d) HandleMovementKeyDown(state, Key::D, now);
            if (current.s && !previous.s) HandleMovementKeyDown(state, Key::S, now);
        }
        else
        {
            if (current.w && !previous.w) LogIgnoredInput("W", state.settings.windowTitle);
            if (current.a && !previous.a) LogIgnoredInput("A", state.settings.windowTitle);
            if (current.d && !previous.d) LogIgnoredInput("D", state.settings.windowTitle);
            if (current.s && !previous.s) LogIgnoredInput("S", state.settings.windowTitle);
        }

        previous = current;
    }

    unsigned __stdcall WorkerThreadProc(void*)
    {
        RuntimeState state;
        std::wstring error;
        if (!biniku::LoadSettings(g_configPath, state.settings, &error))
        {
            PluginLog("Worker could not read controls.ini; movement remains disabled.");
            state.movementEnabled = false;
        }
        else
        {
            state.movementEnabled = state.settings.enabled;
            biniku::SetPhysicalMouseClickTakeoverEnabled(state.settings.mouseClickTakeover);
            biniku::GetFileWriteTime(g_configPath, state.configWriteTime);
            LogWindowDetection(state.settings.windowTitle);
        }

        PluginLog("Keyboard polling worker started (GetAsyncKeyState, 5 ms interval).");
        PluginLog("Hotkey diagnostics enabled: S phase-by-phase; F8 toggle; F12 emergency stop.");
        if (state.settings.safeApproach)
        {
            char approachMessage[192]{};
            _snprintf_s(approachMessage, sizeof(approachMessage), _TRUNCATE,
                "Safe approach enabled: W produces one %d ms forward pulse per press, then auto-releases.",
                state.settings.forwardStepMs);
            PluginLog(approachMessage);
            PluginLog("Safe approach is incremental stepping, not automatic hotspot recognition; a step can still reach a hotspot if started too close.");
        }
        else
        {
            PluginLog("Safe approach disabled: W holds continuous forward movement until key-up.");
        }
        if (state.settings.safeRotation)
        {
            char rotationMessage[224]{};
            _snprintf_s(rotationMessage, sizeof(rotationMessage), _TRUNCATE,
                "Cautious rotation enabled: each A/D press produces one %d ms 90-degree pulse, then auto-releases.",
                state.settings.rotationStepMs);
            PluginLog(rotationMessage);
        }
        else
        {
            PluginLog("Cautious rotation disabled: A/D remain held until their keys are released.");
        }
        PluginLog("Input backend: virtualized GetCursorPos/SetCursorPos plus PostMessageW mouse-button messages.");
        PluginLog("Keyboard movement updates AI6WIN's virtual cursor coordinates; the plugin does not move the desktop cursor.");
        PluginLog(state.settings.mouseClickTakeover ? "Physical mouse movement is ignored while virtual cursor mode is active; a physical left-click restores native mouse control." : "Physical mouse movement is ignored while virtual cursor mode is active; click takeover is disabled in controls.ini.");
        PluginLog("DirectInput device-state polling is not virtualized in this build; if AI6WIN reads mouse buttons through DirectInput, a device-state shim may still be required.");

        PhysicalKeys previous{};
        bool previousGameFocused = false;
        ULONGLONG nextConfigCheck = GetTickCount64() + 250;

        for (;;)
        {
            const ULONGLONG now = GetTickCount64();
            ReloadSettingsIfChanged(state, now, nextConfigCheck);

            const bool gameFocused = biniku::IsGameWindowFocused(state.settings.windowTitle);
            if (gameFocused != previousGameFocused)
            {
                LogFocusChange(gameFocused, state.settings.windowTitle);
                if (!gameFocused)
                    CancelActiveInput(state);
                previousGameFocused = gameFocused;
            }

            const PhysicalKeys current = ReadPhysicalKeys();
            ProcessKeyboard(state, current, previous, gameFocused, now);

            if (!gameFocused && (state.mouseButtonDown || state.turnPhase != TurnPhase::Idle))
                CancelActiveInput(state);

            const ULONGLONG tickNow = GetTickCount64();
            TickTurnSequence(state, tickNow);
            TickSafeForwardStep(state, tickNow);
            TickSafeRotationStep(state, tickNow);
            Sleep(5);
        }
        return 0;
    }
}

void StartBinikuKeyboardRuntime(HMODULE module) noexcept
{
    if (InterlockedCompareExchange(&g_runtimeStarted, 1, 0) != 0)
        return;

    g_configPath = biniku::CombinePath(biniku::GetModuleDirectory(module), L"controls.ini");

    // Patch only AI6WIN.exe's USER32 import slots. This lets the game observe
    // a keyboard-controlled virtual cursor without moving the OS cursor.
    biniku::InstallVirtualCursorHooks(GetModuleHandleW(nullptr));

    biniku::Settings initial;
    std::wstring error;
    if (biniku::LoadSettings(g_configPath, initial, &error))
    {
        PluginLog("Loaded controls.ini (legacy v0.3.1 settings are supported).");
    }
    else
    {
        PluginLog("Could not initialize controls.ini; defaults will be retried by the worker.");
    }

    const auto workerHandleValue = _beginthreadex(nullptr, 0, WorkerThreadProc, nullptr, 0, nullptr);
    HANDLE workerThread = reinterpret_cast<HANDLE>(workerHandleValue);
    if (!workerThread)
    {
        PluginLog("Could not create keyboard polling worker; movement will remain inactive.");
        return;
    }

    CloseHandle(workerThread);
}
