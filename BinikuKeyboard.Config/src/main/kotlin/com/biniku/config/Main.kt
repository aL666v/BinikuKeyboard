package com.biniku.config

import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.unit.DpSize
import androidx.compose.ui.unit.dp
import androidx.compose.ui.window.Window
import androidx.compose.ui.window.application
import androidx.compose.ui.window.rememberWindowState
import com.sun.jna.Memory
import com.sun.jna.Native
import com.sun.jna.NativeLibrary
import java.awt.Window as AwtWindow

// KDE Breeze Dark palette values from the supplied Compose Desktop reference project.
private val BreezeDarkColors = darkColorScheme(
    primary = Color(0xFF3DAEE9),
    onPrimary = Color(0xFFFCFCFC),
    primaryContainer = Color(0xFF1E5774),
    onPrimaryContainer = Color(0xFFFCFCFC),
    secondary = Color(0xFFA1A9B1),
    onSecondary = Color(0xFF202326),
    secondaryContainer = Color(0xFF292C30),
    onSecondaryContainer = Color(0xFFFCFCFC),
    tertiary = Color(0xFF1D99F3),
    background = Color(0xFF141618),
    onBackground = Color(0xFFFCFCFC),
    surface = Color(0xFF202326),
    onSurface = Color(0xFFFCFCFC),
    surfaceVariant = Color(0xFF292C30),
    onSurfaceVariant = Color(0xFFA1A9B1),
    outline = Color(0xFF4B5157),
    outlineVariant = Color(0xFF3B4147),
    error = Color(0xFFDA4453),
    onError = Color(0xFFFCFCFC),
)

private val BreezeDarkShapes = Shapes(
    extraSmall = RoundedCornerShape(3.dp),
    small = RoundedCornerShape(4.dp),
    medium = RoundedCornerShape(4.dp),
    large = RoundedCornerShape(6.dp),
    extraLarge = RoundedCornerShape(6.dp),
)

fun main() = application {
    val windowState = rememberWindowState(size = DpSize(1120.dp, 900.dp))
    Window(
        onCloseRequest = ::exitApplication,
        title = "BinikuKeyboard Configuration",
        state = windowState,
        resizable = true,
    ) {
        val awtWindow = this.window
        LaunchedEffect(awtWindow) {
            WindowsChrome.applyDarkTitleBar(awtWindow)
        }
        MaterialTheme(colorScheme = BreezeDarkColors, shapes = BreezeDarkShapes) {
            ConfigApp(onClose = ::exitApplication)
        }
    }
}

/** Uses the dark Windows caption bar attributes from the supplied reference project. */
private object WindowsChrome {
    fun applyDarkTitleBar(window: AwtWindow) {
        if (!System.getProperty("os.name", "").startsWith("Windows", ignoreCase = true)) return
        runCatching {
            val hwnd = Native.getComponentPointer(window) ?: return
            val value = Memory(4L).apply { setInt(0L, 1) }
            val function = NativeLibrary.getInstance("dwmapi").getFunction("DwmSetWindowAttribute")
            val result = function.invokeInt(arrayOf(hwnd, 20, value, 4))
            if (result != 0) function.invokeInt(arrayOf(hwnd, 19, value, 4))
        }
    }
}
