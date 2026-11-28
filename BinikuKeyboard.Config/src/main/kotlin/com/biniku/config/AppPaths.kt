package com.biniku.config

import java.nio.file.Files
import java.nio.file.Path
import java.nio.file.Paths
import java.util.prefs.Preferences
import javax.swing.JFileChooser
import javax.swing.filechooser.FileNameExtensionFilter

object AppPaths {
    private const val PREF_KEY = "controlsIniPath"
    private val preferences = Preferences.userRoot().node("BinikuKeyboard/Config")

    fun initialConfigPath(): Path? {
        System.getProperty("binikukeyboard.ini")?.takeIf { it.isNotBlank() }?.let {
            return Paths.get(it).toAbsolutePath().normalize()
        }

        preferences.get(PREF_KEY, null)?.takeIf { it.isNotBlank() }?.let { saved ->
            val savedPath = runCatching { Paths.get(saved).toAbsolutePath().normalize() }.getOrNull()
            if (savedPath != null && (Files.exists(savedPath) || Files.isDirectory(savedPath.parent))) {
                return savedPath
            }
        }

        val cwd = runCatching { Paths.get(System.getProperty("user.dir")).toAbsolutePath().normalize() }.getOrNull()
        val codePath = runCatching {
            Paths.get(AppPaths::class.java.protectionDomain.codeSource.location.toURI()).toAbsolutePath().normalize()
        }.getOrNull()
        if (cwd != null && Files.isRegularFile(cwd.resolve("AI6WIN.exe"))) {
            return cwd.resolve("controls.ini")
        }
        val candidates = buildList {
            if (cwd != null) add(cwd.resolve("controls.ini"))
            if (codePath != null) {
                val base = if (Files.isDirectory(codePath)) codePath else codePath.parent
                if (base != null) {
                    if (Files.isRegularFile(base.resolve("AI6WIN.exe"))) add(base.resolve("controls.ini"))
                    add(base.resolve("controls.ini"))
                    base.parent?.let { add(it.resolve("controls.ini")) }
                }
            }
        }.distinct()
        return candidates.firstOrNull { Files.isRegularFile(it) }
    }

    fun rememberConfigPath(path: Path) {
        preferences.put(PREF_KEY, path.toAbsolutePath().normalize().toString())
        runCatching { preferences.flush() }
    }

    /** Select the game's executable; the editor always writes controls.ini beside it. */
    fun chooseGameExecutable(): Path? {
        val chooser = JFileChooser().apply {
            dialogTitle = "Locate Biniku no Kaori (AI6WIN.exe)"
            dialogType = JFileChooser.OPEN_DIALOG
            fileSelectionMode = JFileChooser.FILES_ONLY
            isAcceptAllFileFilterUsed = true
            fileFilter = FileNameExtensionFilter("AI6WIN.exe (Windows executable)", "exe")
        }
        if (chooser.showOpenDialog(null) != JFileChooser.APPROVE_OPTION) return null
        val selected = chooser.selectedFile?.toPath()?.toAbsolutePath()?.normalize() ?: return null
        require(selected.fileName.toString().equals("AI6WIN.exe", ignoreCase = true)) {
            "Please select AI6WIN.exe from the Biniku no Kaori game folder."
        }
        return selected.resolveSibling("controls.ini")
    }

    fun gameFolder(configPath: Path): Path = configPath.toAbsolutePath().parent
    fun logPath(configPath: Path): Path = gameFolder(configPath).resolve("BinikuKeyboard.log")
}
