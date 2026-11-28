package com.biniku.config

import com.sun.jna.Native
import com.sun.jna.Pointer
import com.sun.jna.WString
import com.sun.jna.win32.StdCallLibrary
import java.nio.charset.StandardCharsets
import java.nio.file.Files
import java.nio.file.Path
import java.nio.file.StandardCopyOption
import java.util.Locale
import java.util.concurrent.locks.ReentrantLock
import kotlin.concurrent.withLock

private const val CONFIG_MUTEX = "Local\\BinikuKeyboard_ControlsIniMutex"

/** Mirrors the settings consumed by BinikuKeyboard.ASI and Shared/BinikuConfig.cpp. */
data class BinikuSettings(
    val enabled: Boolean = true,
    val windowTitle: String = "Scent of Seductive Flesh",
    val leftX: Int = 100,
    val centerX: Int = 400,
    val rightX: Int = 700,
    val mouseY: Int = 300,
    val mouseClickTakeover: Boolean = false,
    val safeApproach: Boolean = true,
    val forwardStepMs: Int = 90,
    val safeRotation: Boolean = true,
    val rotationStepMs: Int = 80,
    val turnPressMs: Int = 80,
    val turnGapMs: Int = 350,
)

data class SettingsValidation(val settings: BinikuSettings?, val error: String? = null)

object ControlsConfig {
    private val localLock = ReentrantLock()
    private val sectionRegex = Regex("^\\s*\\[([^]]+)]\\s*$")
    private val keyRegex = Regex("^(\\s*[^=]+?\\s*=\\s*)(.*)$")

    interface Kernel32 : StdCallLibrary {
        fun CreateMutexW(attributes: Pointer?, initialOwner: Boolean, name: WString): Pointer?
        fun WaitForSingleObject(handle: Pointer, milliseconds: Int): Int
        fun ReleaseMutex(handle: Pointer): Boolean
        fun CloseHandle(handle: Pointer): Boolean
    }

    private val kernel32: Kernel32? by lazy {
        if (!isWindows()) null
        else Native.load("kernel32", Kernel32::class.java) as Kernel32
    }

    fun load(path: Path): BinikuSettings = withConfigMutex {
        if (!Files.isRegularFile(path)) {
            val defaults = BinikuSettings()
            updateFile(path, settingsValues(defaults))
            return@withConfigMutex defaults
        }
        val raw = Files.readString(path, StandardCharsets.UTF_8).removePrefix("\uFEFF")
        val values = parseIni(raw)
        fun value(section: String, key: String, fallback: String): String =
            values[IniKey(section, key)]?.trim().orEmpty().ifEmpty { fallback }
        fun int(section: String, key: String, fallback: Int): Int =
            value(section, key, fallback.toString()).toIntOrNull() ?: fallback
        fun bool(section: String, key: String, fallback: Boolean): Boolean =
            when (value(section, key, if (fallback) "1" else "0").lowercase(Locale.ROOT)) {
                "1", "true", "yes", "on" -> true
                "0", "false", "no", "off" -> false
                else -> fallback
            }

        BinikuSettings(
            enabled = bool("General", "Enabled", true),
            windowTitle = value("Game", "WindowTitle", "Scent of Seductive Flesh"),
            leftX = int("Input", "LeftX", 100),
            centerX = int("Input", "CenterX", 400),
            rightX = int("Input", "RightX", 700),
            mouseY = int("Input", "MouseY", 300),
            // The tested setup keeps physical click takeover disabled, so new files default safely.
            mouseClickTakeover = bool("Input", "MouseClickTakeover", false),
            safeApproach = bool("Approach", "SafeApproach", true),
            forwardStepMs = int("Approach", "ForwardStepMs", 90),
            safeRotation = bool("Approach", "SafeRotation", true),
            rotationStepMs = int("Approach", "RotationStepMs", 80),
            turnPressMs = int("Turn", "PressMs", 80),
            turnGapMs = int("Turn", "GapMs", 350),
        )
    }

    fun save(path: Path, settings: BinikuSettings) {
        validate(settings)?.let { throw IllegalArgumentException(it) }
        withConfigMutex {
            updateFile(path, settingsValues(settings))
        }
    }

    /** Writes only General/Enabled, leaving unsaved fields in the UI and all other INI values intact. */
    fun saveEnabled(path: Path, enabled: Boolean) = withConfigMutex {
        updateFile(path, mapOf(IniKey("General", "Enabled") to flag(enabled)))
    }

    fun validate(settings: BinikuSettings): String? {
        if (settings.windowTitle.isBlank()) return "Enter part of the game's window title."
        if (settings.leftX !in 0..799) return "Left X must be between 0 and 799."
        if (settings.centerX !in 0..799) return "Center X must be between 0 and 799."
        if (settings.rightX !in 0..799) return "Right X must be between 0 and 799."
        if (settings.mouseY !in 0..599) return "Mouse Y must be between 0 and 599."
        if (!(settings.leftX < settings.centerX && settings.centerX < settings.rightX)) {
            return "X positions must be ordered: Left X < Center X < Right X."
        }
        if (settings.turnPressMs !in 20..500) return "S press duration must be between 20 and 500 ms."
        if (settings.turnGapMs !in 100..2000) return "S rotation gap must be between 100 and 2000 ms."
        if (settings.forwardStepMs !in 25..1000) return "Forward step duration must be between 25 and 1000 ms."
        if (settings.rotationStepMs !in 20..500) return "A/D rotation pulse duration must be between 20 and 500 ms."
        return null
    }

    private fun settingsValues(settings: BinikuSettings): Map<IniKey, String> = linkedMapOf(
        IniKey("General", "Enabled") to flag(settings.enabled),
        IniKey("Game", "WindowTitle") to settings.windowTitle.trim(),
        IniKey("Input", "LeftX") to settings.leftX.toString(),
        IniKey("Input", "CenterX") to settings.centerX.toString(),
        IniKey("Input", "RightX") to settings.rightX.toString(),
        IniKey("Input", "MouseY") to settings.mouseY.toString(),
        IniKey("Input", "MouseClickTakeover") to flag(settings.mouseClickTakeover),
        IniKey("Approach", "SafeApproach") to flag(settings.safeApproach),
        IniKey("Approach", "ForwardStepMs") to settings.forwardStepMs.toString(),
        IniKey("Approach", "SafeRotation") to flag(settings.safeRotation),
        IniKey("Approach", "RotationStepMs") to settings.rotationStepMs.toString(),
        IniKey("Turn", "PressMs") to settings.turnPressMs.toString(),
        IniKey("Turn", "GapMs") to settings.turnGapMs.toString(),
    )

    private fun updateFile(path: Path, updates: Map<IniKey, String>) {
        val parent = path.toAbsolutePath().parent
            ?: throw IllegalStateException("Could not resolve the configuration folder.")
        Files.createDirectories(parent)
        val oldText = if (Files.isRegularFile(path)) {
            Files.readString(path, StandardCharsets.UTF_8).removePrefix("\uFEFF")
        } else ""
        val newText = mergeIni(oldText, updates)
        val temp = Files.createTempFile(parent, "controls-", ".tmp")
        try {
            Files.writeString(temp, newText, StandardCharsets.UTF_8)
            try {
                Files.move(temp, path, StandardCopyOption.REPLACE_EXISTING, StandardCopyOption.ATOMIC_MOVE)
            } catch (_: Exception) {
                Files.move(temp, path, StandardCopyOption.REPLACE_EXISTING)
            }
        } finally {
            Files.deleteIfExists(temp)
        }
    }

    private data class IniKey(val section: String, val key: String) {
        override fun equals(other: Any?): Boolean = other is IniKey &&
            section.equals(other.section, ignoreCase = true) && key.equals(other.key, ignoreCase = true)

        override fun hashCode(): Int = 31 * section.lowercase(Locale.ROOT).hashCode() +
            key.lowercase(Locale.ROOT).hashCode()
    }

    private fun parseIni(raw: String): Map<IniKey, String> {
        val values = linkedMapOf<IniKey, String>()
        var section = ""
        raw.lineSequence().forEach { line ->
            val trimmed = line.trim()
            if (trimmed.isEmpty() || trimmed.startsWith(';') || trimmed.startsWith('#')) return@forEach
            val header = sectionRegex.matchEntire(trimmed)
            if (header != null) {
                section = header.groupValues[1].trim()
                return@forEach
            }
            val equals = line.indexOf('=')
            if (equals <= 0) return@forEach
            val key = line.substring(0, equals).trim()
            if (key.isNotEmpty()) values[IniKey(section, key)] = line.substring(equals + 1).trim()
        }
        return values
    }

    /** Updates recognized keys while retaining comments, unknown keys, and unrelated sections. */
    private fun mergeIni(raw: String, updates: Map<IniKey, String>): String {
        val newline = if (raw.contains("\r\n")) "\r\n" else "\n"
        val hadFinalNewline = raw.endsWith('\n') || raw.endsWith('\r')
        val sourceLines = raw.replace("\r\n", "\n").replace('\r', '\n')
            .split('\n').toMutableList()
        if (hadFinalNewline && sourceLines.lastOrNull() == "") sourceLines.removeAt(sourceLines.lastIndex)

        val pending = LinkedHashMap(updates)
        val output = mutableListOf<String>()
        var currentSection = ""
        fun flushSection(section: String) {
            if (section.isBlank()) return
            val missing = pending.entries.filter { it.key.section.equals(section, ignoreCase = true) }
            if (missing.isNotEmpty()) {
                missing.forEach { (key, value) ->
                    output += "${key.key}=$value"
                    pending.remove(key)
                }
            }
        }

        sourceLines.forEach { line ->
            val header = sectionRegex.matchEntire(line.trim())
            if (header != null) {
                flushSection(currentSection)
                currentSection = header.groupValues[1].trim()
                output += line
                return@forEach
            }

            val keyMatch = keyRegex.matchEntire(line)
            if (keyMatch != null) {
                val keyName = line.substringBefore('=').trim()
                val target = IniKey(currentSection, keyName)
                val replacement = pending.remove(target)
                if (replacement != null) {
                    output += keyMatch.groupValues[1] + replacement
                } else {
                    output += line
                }
            } else {
                output += line
            }
        }
        flushSection(currentSection)

        val newSections = pending.entries.groupBy { it.key.section }
        newSections.forEach { (section, entries) ->
            if (output.isNotEmpty() && output.last().isNotBlank()) output += ""
            output += "[$section]"
            entries.forEach { (key, value) -> output += "${key.key}=$value" }
        }

        val result = output.joinToString(newline)
        return if (hadFinalNewline || result.isNotEmpty()) result + newline else result
    }

    private fun flag(value: Boolean) = if (value) "1" else "0"

    private inline fun <T> withConfigMutex(block: () -> T): T {
        if (!isWindows()) return localLock.withLock(block)
        val api = kernel32 ?: return localLock.withLock(block)
        val handle = api.CreateMutexW(null, false, WString(CONFIG_MUTEX))
            ?: throw IllegalStateException("Could not create the controls.ini mutex.")
        var acquired = false
        try {
            val wait = api.WaitForSingleObject(handle, 3000)
            if (wait != WAIT_OBJECT_0 && wait != WAIT_ABANDONED) {
                throw IllegalStateException("Could not lock controls.ini (Windows wait code $wait).")
            }
            acquired = true
            return block()
        } finally {
            if (acquired) api.ReleaseMutex(handle)
            api.CloseHandle(handle)
        }
    }

    private fun isWindows() = System.getProperty("os.name", "").startsWith("Windows", ignoreCase = true)

    private const val WAIT_OBJECT_0 = 0
    private const val WAIT_ABANDONED = 0x80
}
