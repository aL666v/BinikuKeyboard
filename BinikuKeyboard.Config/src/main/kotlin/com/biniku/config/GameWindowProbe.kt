package com.biniku.config

import com.sun.jna.Native
import com.sun.jna.Pointer
import com.sun.jna.win32.StdCallLibrary
import com.sun.jna.win32.W32APIOptions

interface User32 : StdCallLibrary {
    fun EnumWindows(callback: WindowEnumProc, data: Pointer?): Boolean
    fun GetWindowText(hwnd: Pointer?, text: CharArray, maxCount: Int): Int
    fun IsWindowVisible(hwnd: Pointer?): Boolean
    fun GetForegroundWindow(): Pointer?
}

interface WindowEnumProc : StdCallLibrary.StdCallCallback {
    fun callback(hwnd: Pointer?, data: Pointer?): Boolean
}

data class GameWindowStatus(val summary: String, val matchedTitle: String? = null, val focused: Boolean = false)

object GameWindowProbe {
    private val user32: User32? by lazy {
        if (!System.getProperty("os.name", "").startsWith("Windows", ignoreCase = true)) null
        else Native.load("user32", User32::class.java, W32APIOptions.UNICODE_OPTIONS) as User32
    }

    fun inspect(titleFragment: String): GameWindowStatus {
        if (titleFragment.isBlank()) return GameWindowStatus("Enter a window-title fragment to detect the game.")
        val api = user32 ?: return GameWindowStatus("Game-window detection is available on Windows only.")
        var foundHandle: Pointer? = null
        var foundTitle: String? = null
        val callback = object : WindowEnumProc {
            override fun callback(hwnd: Pointer?, data: Pointer?): Boolean {
                if (hwnd == null || !api.IsWindowVisible(hwnd)) return true
                val buffer = CharArray(1024)
                val length = api.GetWindowText(hwnd, buffer, buffer.size)
                if (length <= 0) return true
                val title = String(buffer, 0, length)
                if (title.contains(titleFragment, ignoreCase = true)) {
                    foundHandle = hwnd
                    foundTitle = title
                    return false
                }
                return true
            }
        }
        return try {
            api.EnumWindows(callback, null)
            val handle = foundHandle
            val title = foundTitle
            val foreground = api.GetForegroundWindow()
            when {
                handle == null || title == null -> GameWindowStatus("Game window not detected.")
                foreground != null && Pointer.nativeValue(handle) == Pointer.nativeValue(foreground) ->
                    GameWindowStatus("Game window found and focused.", title, true)
                else -> GameWindowStatus("Game window found, but not focused.", title, false)
            }
        } catch (error: Throwable) {
            GameWindowStatus("Could not inspect game windows: ${error.message ?: "Windows API error"}")
        }
    }
}
