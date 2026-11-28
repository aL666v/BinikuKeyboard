package com.biniku.config

import androidx.compose.foundation.BorderStroke
import androidx.compose.foundation.background
import androidx.compose.foundation.border
import androidx.compose.foundation.interaction.MutableInteractionSource
import androidx.compose.foundation.interaction.collectIsFocusedAsState
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Box
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.text.BasicTextField
import androidx.compose.foundation.text.KeyboardOptions
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.Checkbox
import androidx.compose.material3.CheckboxDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.SolidColor
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.input.KeyboardType
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.delay
import kotlinx.coroutines.isActive
import kotlinx.coroutines.launch
import kotlinx.coroutines.withContext
import java.awt.Desktop
import java.nio.file.Files
import java.nio.file.Path

private val PageBackground = Color(0xFF141618)
private val Panel = Color(0xFF202326)
private val PanelAlt = Color(0xFF292C30)
private val PanelBorder = Color(0xFF41474D)
private val Accent = Color(0xFF3DAEE9)
private val PrimaryText = Color(0xFFFCFCFC)
private val MutedText = Color(0xFFA1A9B1)
private val ErrorText = Color(0xFFDA4453)
private val InputBackground = Color(0xFF141618)
private val Success = Color(0xFF27AE60)

private data class BinikuForm(
    val enabled: Boolean = true,
    val windowTitle: String = "Scent of Seductive Flesh",
    val leftX: String = "100",
    val centerX: String = "400",
    val rightX: String = "700",
    val mouseY: String = "300",
    val mouseClickTakeover: Boolean = false,
    val safeApproach: Boolean = true,
    val forwardStepMs: String = "90",
    val safeRotation: Boolean = true,
    val rotationStepMs: String = "80",
    val turnPressMs: String = "80",
    val turnGapMs: String = "350",
) {
    fun toSettings(): SettingsValidation {
        fun number(label: String, value: String, range: IntRange): Pair<Int?, String?> {
            val parsed = value.toIntOrNull()
                ?: return null to "$label must be a whole number."
            if (parsed !in range) return null to "$label must be between ${range.first} and ${range.last}."
            return parsed to null
        }

        if (windowTitle.isBlank()) return SettingsValidation(null, "Enter part of the game's window title.")
        val left = number("Left X", leftX, 0..799).let { it.first ?: return SettingsValidation(null, it.second) }
        val center = number("Center X", centerX, 0..799).let { it.first ?: return SettingsValidation(null, it.second) }
        val right = number("Right X", rightX, 0..799).let { it.first ?: return SettingsValidation(null, it.second) }
        val y = number("Mouse Y", mouseY, 0..599).let { it.first ?: return SettingsValidation(null, it.second) }
        val forward = number("Forward step duration", forwardStepMs, 25..1000).let { it.first ?: return SettingsValidation(null, it.second) }
        val rotation = number("A/D rotation pulse duration", rotationStepMs, 20..500).let { it.first ?: return SettingsValidation(null, it.second) }
        val press = number("S press duration", turnPressMs, 20..500).let { it.first ?: return SettingsValidation(null, it.second) }
        val gap = number("S rotation gap", turnGapMs, 100..2000).let { it.first ?: return SettingsValidation(null, it.second) }

        if (!(left < center && center < right)) {
            return SettingsValidation(null, "X positions must be ordered: Left X < Center X < Right X.")
        }
        return SettingsValidation(
            BinikuSettings(
                enabled = enabled,
                windowTitle = windowTitle.trim(),
                leftX = left,
                centerX = center,
                rightX = right,
                mouseY = y,
                mouseClickTakeover = mouseClickTakeover,
                safeApproach = safeApproach,
                forwardStepMs = forward,
                safeRotation = safeRotation,
                rotationStepMs = rotation,
                turnPressMs = press,
                turnGapMs = gap,
            ),
        )
    }
}

private fun BinikuSettings.toForm() = BinikuForm(
    enabled = enabled,
    windowTitle = windowTitle,
    leftX = leftX.toString(),
    centerX = centerX.toString(),
    rightX = rightX.toString(),
    mouseY = mouseY.toString(),
    mouseClickTakeover = mouseClickTakeover,
    safeApproach = safeApproach,
    forwardStepMs = forwardStepMs.toString(),
    safeRotation = safeRotation,
    rotationStepMs = rotationStepMs.toString(),
    turnPressMs = turnPressMs.toString(),
    turnGapMs = turnGapMs.toString(),
)

@Composable
fun ConfigApp(onClose: () -> Unit) {
    val scope = rememberCoroutineScope()
    val initialPath = remember { AppPaths.initialConfigPath() }
    var configPath by remember { mutableStateOf(initialPath) }
    var form by remember { mutableStateOf(BinikuForm()) }
    var savedForm by remember { mutableStateOf(form) }
    var statusMessage by remember { mutableStateOf(if (initialPath == null) "Locate AI6WIN.exe to connect this editor to the game folder." else "Loading controls.ini…") }
    var gameWindowStatus by remember { mutableStateOf(GameWindowStatus("Checking game window…")) }
    var alertMessage by remember { mutableStateOf<String?>(null) }
    var showReloadConfirmation by remember { mutableStateOf(false) }
    val dirty = form != savedForm

    fun loadFromDisk(path: Path) {
        scope.launch {
            val result = runCatching {
                withContext(Dispatchers.IO) {
                    val existed = Files.isRegularFile(path)
                    val loaded = ControlsConfig.load(path)
                    existed to loaded
                }
            }
            // A user may select another game folder while this disk operation is running.
            // Ignore stale results instead of showing settings from the previous target.
            if (configPath != path) return@launch
            result
                .onSuccess { (existed, loaded) ->
                    val loadedForm = loaded.toForm()
                    form = loadedForm
                    savedForm = loadedForm
                    statusMessage = if (existed) {
                        "Settings loaded from controls.ini."
                    } else {
                        "Created controls.ini with safe default settings."
                    }
                }
                .onFailure { error ->
                    alertMessage = "Could not read controls.ini: ${error.message ?: "Unknown error"}"
                    statusMessage = "Configuration could not be loaded."
                }
        }
    }

    LaunchedEffect(configPath) {
        val path = configPath
        if (path == null) {
            statusMessage = "Locate AI6WIN.exe to choose the game folder."
        } else {
            loadFromDisk(path)
        }
    }

    LaunchedEffect(configPath, form.windowTitle) {
        val path = configPath
        if (path == null) {
            gameWindowStatus = GameWindowStatus("Choose the game folder to begin.")
        } else {
            while (isActive) {
                gameWindowStatus = withContext(Dispatchers.IO) { GameWindowProbe.inspect(form.windowTitle) }
                delay(1800)
            }
        }
    }

    fun setEnabledImmediately(enabled: Boolean) {
        val path = configPath
        if (path == null) {
            statusMessage = "Locate AI6WIN.exe before changing the movement enable state."
            return
        }
        form = form.copy(enabled = enabled)
        scope.launch {
            runCatching { withContext(Dispatchers.IO) { ControlsConfig.saveEnabled(path, enabled) } }
                .onSuccess {
                    savedForm = savedForm.copy(enabled = enabled)
                    statusMessage = if (enabled) "Keyboard movement enabled in controls.ini." else "Keyboard movement disabled in controls.ini."
                }
                .onFailure { error ->
                    form = form.copy(enabled = savedForm.enabled)
                    alertMessage = "Could not update the movement enable state: ${error.message ?: "Unknown error"}"
                }
        }
    }

    fun saveAllSettings() {
        val path = configPath
        if (path == null) {
            alertMessage = "Locate AI6WIN.exe first. The editor saves controls.ini beside the game executable."
            return
        }
        val validation = form.toSettings()
        val settings = validation.settings
        if (settings == null) {
            alertMessage = validation.error ?: "Check the settings and try again."
            return
        }
        scope.launch {
            runCatching { withContext(Dispatchers.IO) { ControlsConfig.save(path, settings) } }
                .onSuccess {
                    val clean = settings.toForm()
                    form = clean
                    savedForm = clean
                    statusMessage = "Settings saved. The ASI plugin reloads controls.ini automatically."
                }
                .onFailure { error ->
                    alertMessage = "Could not save controls.ini: ${error.message ?: "Unknown error"}"
                    statusMessage = "Save failed."
                }
        }
    }

    fun reloadSettings() {
        if (dirty) {
            showReloadConfirmation = true
        } else {
            configPath?.let(::loadFromDisk)
        }
    }

    fun emergencyStop() = setEnabledImmediately(false)

    fun chooseGameFolder() {
        try {
            val path = AppPaths.chooseGameExecutable() ?: return
            configPath = path
            AppPaths.rememberConfigPath(path)
            statusMessage = "Game folder selected. Loading controls.ini…"
        } catch (error: IllegalArgumentException) {
            alertMessage = error.message ?: "The selected file was not AI6WIN.exe."
        } catch (error: Throwable) {
            alertMessage = "Could not select the game executable: ${error.message ?: "Unknown error"}"
        }
    }

    fun openPath(path: Path) {
        try {
            if (!Desktop.isDesktopSupported()) throw IllegalStateException("Windows desktop file actions are unavailable.")
            if (!Files.exists(path)) throw IllegalStateException("File does not exist: $path")
            Desktop.getDesktop().open(path.toFile())
        } catch (error: Throwable) {
            alertMessage = error.message ?: "Could not open the requested path."
        }
    }

    Surface(modifier = Modifier.fillMaxSize(), color = PageBackground) {
        Column(Modifier.fillMaxSize()) {
            HeaderBar()
            HorizontalDivider(color = PanelBorder)

            val scrollState = rememberScrollState()
            Column(
                modifier = Modifier.weight(1f).fillMaxWidth().verticalScroll(scrollState).padding(horizontal = 28.dp, vertical = 22.dp),
                verticalArrangement = Arrangement.spacedBy(18.dp),
            ) {
                // One page, with the previous navigation names retained as section headings.
                SectionPanel("Overview", "Keyboard-driven exploration controls for Biniku no Kaori.") {
                    Row(horizontalArrangement = Arrangement.spacedBy(10.dp), verticalAlignment = Alignment.CenterVertically) {
                        StatusPill(
                            text = if (form.enabled) "MOVEMENT ENABLED" else "MOVEMENT DISABLED",
                            tone = if (form.enabled) Success else ErrorText,
                        )
                        StatusPill(
                            text = when {
                                gameWindowStatus.focused -> "GAME FOCUSED"
                                gameWindowStatus.matchedTitle != null -> "GAME FOUND"
                                else -> "GAME NOT DETECTED"
                            },
                            tone = if (gameWindowStatus.matchedTitle != null) Accent else MutedText,
                        )
                    }
                    Text(gameWindowStatus.summary, color = MutedText, fontSize = 13.sp)
                    ToggleSetting(
                        title = "Enable keyboard movement",
                        description = "Writes the Enabled flag to controls.ini immediately.",
                        checked = form.enabled,
                        onCheckedChange = ::setEnabledImmediately,
                        enabled = configPath != null,
                    )
                    HorizontalDivider(color = PanelBorder)
                    Text("Keyboard reference", color = PrimaryText, fontWeight = FontWeight.SemiBold, fontSize = 14.sp)
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                        KeyPill("W", "Forward step")
                        KeyPill("A", "Turn left")
                        KeyPill("D", "Turn right")
                        KeyPill("S", "Turn around")
                    }
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                        KeyPill("F8", "Toggle movement")
                        KeyPill("F12", "Emergency stop")
                    }
                    Text(
                        "F8 and F12 are in-game controls. The switch above sets the Enabled value stored in controls.ini.",
                        color = MutedText,
                        fontSize = 12.sp,
                    )
                }

                SectionPanel("Game", "Choose the game folder and set the window-title fragment used by the ASI.") {
                    SettingRow("Window title contains", "The plugin finds a window whose title contains this text.") {
                        BreezeTextField(form.windowTitle, { form = form.copy(windowTitle = it) }, Modifier.width(360.dp))
                    }
                    Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                        BreezeActionButton("Locate AI6WIN.exe", onClick = ::chooseGameFolder, primary = false)
                        Column(Modifier.weight(1f)) {
                            Text("Configuration target", color = PrimaryText, fontSize = 13.sp, fontWeight = FontWeight.SemiBold)
                            Text(
                                configPath?.toString() ?: "No game folder selected",
                                color = MutedText,
                                fontSize = 12.sp,
                            )
                        }
                    }
                    Text(
                        "The configuration utility reads and writes controls.ini beside AI6WIN.exe. Your selection is remembered for the next launch.",
                        color = MutedText,
                        fontSize = 12.sp,
                    )
                    Text(gameWindowStatus.summary, color = if (gameWindowStatus.matchedTitle != null) Success else MutedText, fontSize = 12.sp)
                }

                SectionPanel("Movement", "Tune the timed W, A/D and S inputs. The cautious modes require a fresh key press for every step.") {
                    ToggleSetting(
                        title = "Cautious forward stepping",
                        description = "W performs one short forward pulse, then releases. Press W again for the next step.",
                        checked = form.safeApproach,
                        onCheckedChange = { form = form.copy(safeApproach = it) },
                    )
                    SettingRow("Forward step duration (ms)", "Default: 90 ms. This limits one W press when cautious stepping is enabled.") {
                        BreezeTextField(form.forwardStepMs, { form = form.copy(forwardStepMs = it) }, Modifier.width(112.dp), numeric = true)
                    }
                    HorizontalDivider(color = PanelBorder)
                    ToggleSetting(
                        title = "Cautious A/D rotation",
                        description = "A or D performs one timed 90-degree rotation pulse, then releases. A fresh press is required for another turn.",
                        checked = form.safeRotation,
                        onCheckedChange = { form = form.copy(safeRotation = it) },
                    )
                    SettingRow("Rotation pulse duration (ms)", "Default: 80 ms. Adjust gradually if a single pulse does not complete the turn.") {
                        BreezeTextField(form.rotationStepMs, { form = form.copy(rotationStepMs = it) }, Modifier.width(112.dp), numeric = true)
                    }
                    HorizontalDivider(color = PanelBorder)
                    Text("S — 180-degree turnaround", color = PrimaryText, fontSize = 14.sp, fontWeight = FontWeight.SemiBold)
                    Row(horizontalArrangement = Arrangement.spacedBy(18.dp)) {
                        SettingCell("Press duration (ms)", form.turnPressMs, { form = form.copy(turnPressMs = it) }, "20–500 ms", Modifier.weight(1f))
                        SettingCell("Gap between pulses (ms)", form.turnGapMs, { form = form.copy(turnGapMs = it) }, "100–2000 ms", Modifier.weight(1f))
                    }
                    Text(
                        "These are timed input pulses, not hotspot recognition. A pulse may still enter Inspection Mode if the game is already close enough to an interactable hotspot.",
                        color = MutedText,
                        fontSize = 12.sp,
                    )
                }

                SectionPanel("Input", "Configure where virtual mouse clicks land inside the 800 × 600 game window.") {
                    Row(horizontalArrangement = Arrangement.spacedBy(14.dp)) {
                        SettingCell("Left X", form.leftX, { form = form.copy(leftX = it) }, "0–799", Modifier.weight(1f))
                        SettingCell("Center X", form.centerX, { form = form.copy(centerX = it) }, "0–799", Modifier.weight(1f))
                        SettingCell("Right X", form.rightX, { form = form.copy(rightX = it) }, "0–799", Modifier.weight(1f))
                        SettingCell("Mouse Y", form.mouseY, { form = form.copy(mouseY = it) }, "0–599", Modifier.weight(1f))
                    }
                    Text("Keep the X positions ordered: Left X < Center X < Right X.", color = MutedText, fontSize = 12.sp)
                    HorizontalDivider(color = PanelBorder)
                    ToggleSetting(
                        title = "Physical left-click takeover",
                        description = "When enabled, a physical left click can take over the virtual input. Leave disabled to keep the desktop mouse stationary during keyboard movement.",
                        checked = form.mouseClickTakeover,
                        onCheckedChange = { form = form.copy(mouseClickTakeover = it) },
                    )
                }

                SectionPanel("Diagnostics", "Check the target files and open the plugin log or game folder.") {
                    DiagnosticPath("Configuration file", configPath?.toString() ?: "Not selected")
                    DiagnosticPath("Plugin log", configPath?.let { AppPaths.logPath(it).toString() } ?: "Not selected")
                    Row(horizontalArrangement = Arrangement.spacedBy(10.dp)) {
                        BreezeActionButton(
                            "Open log",
                            onClick = { configPath?.let { openPath(AppPaths.logPath(it)) } ?: run { statusMessage = "Locate AI6WIN.exe first." } },
                            primary = false,
                        )
                        BreezeActionButton(
                            "Open game folder",
                            onClick = { configPath?.let { openPath(AppPaths.gameFolder(it)) } ?: run { statusMessage = "Locate AI6WIN.exe first." } },
                            primary = false,
                        )
                    }
                    Text(
                        "BinikuKeyboard.log is created beside AI6WIN.exe by the ASI plugin. The original caption-translation d3d9.dll remains independent of this configuration utility.",
                        color = MutedText,
                        fontSize = 12.sp,
                    )
                }
            }

            HorizontalDivider(color = PanelBorder)
            FooterBar(
                status = if (dirty) "●  Unsaved changes" else statusMessage,
                canSave = configPath != null && dirty,
                canReload = configPath != null,
                onReload = ::reloadSettings,
                onSave = ::saveAllSettings,
                onStop = ::emergencyStop,
                onClose = onClose,
            )
        }
    }

    if (showReloadConfirmation) {
        AlertDialog(
            onDismissRequest = { showReloadConfirmation = false },
            title = { Text("Reload settings?") },
            text = { Text("Reload controls.ini and discard the unsaved changes in this window?") },
            confirmButton = {
                TextButton(onClick = {
                    showReloadConfirmation = false
                    configPath?.let(::loadFromDisk)
                }) { Text("Discard changes and reload") }
            },
            dismissButton = { TextButton(onClick = { showReloadConfirmation = false }) { Text("Cancel") } },
            containerColor = Panel,
            titleContentColor = PrimaryText,
            textContentColor = MutedText,
        )
    }

    alertMessage?.let { message ->
        AlertDialog(
            onDismissRequest = { alertMessage = null },
            title = { Text("BinikuKeyboard") },
            text = { Text(message) },
            confirmButton = { TextButton(onClick = { alertMessage = null }) { Text("OK") } },
            containerColor = Panel,
            titleContentColor = PrimaryText,
            textContentColor = MutedText,
        )
    }
}

@Composable
private fun HeaderBar() {
    Row(
        modifier = Modifier.fillMaxWidth().background(Panel).padding(horizontal = 28.dp, vertical = 20.dp),
        verticalAlignment = Alignment.CenterVertically,
    ) {
        Box(
            modifier = Modifier.size(42.dp).background(PanelAlt, RoundedCornerShape(6.dp)).border(1.dp, PanelBorder, RoundedCornerShape(6.dp)),
            contentAlignment = Alignment.Center,
        ) {
            Text("BK", color = Accent, fontWeight = FontWeight.Bold, fontSize = 16.sp)
        }
        Spacer(Modifier.width(14.dp))
        Column(Modifier.weight(1f)) {
            Text("BinikuKeyboard", color = PrimaryText, fontSize = 20.sp, fontWeight = FontWeight.SemiBold)
            Text("Kotlin + Jetpack Compose Desktop · Breeze Dark", color = MutedText, fontSize = 12.sp)
        }
        Text("v0.5.0", color = MutedText, fontSize = 12.sp)
    }
}

@Composable
private fun SectionPanel(title: String, description: String, content: @Composable () -> Unit) {
    Surface(
        modifier = Modifier.fillMaxWidth(),
        color = Panel,
        shape = RoundedCornerShape(6.dp),
        border = BorderStroke(1.dp, PanelBorder),
    ) {
        Column(Modifier.fillMaxWidth().padding(20.dp), verticalArrangement = Arrangement.spacedBy(14.dp)) {
            Column(verticalArrangement = Arrangement.spacedBy(4.dp)) {
                Text(title, color = PrimaryText, fontSize = 18.sp, fontWeight = FontWeight.SemiBold)
                Text(description, color = MutedText, fontSize = 12.sp)
            }
            content()
        }
    }
}

@Composable
private fun SettingRow(title: String, description: String, control: @Composable () -> Unit) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(20.dp)) {
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(3.dp)) {
            Text(title, color = PrimaryText, fontSize = 13.sp, fontWeight = FontWeight.Medium)
            Text(description, color = MutedText, fontSize = 11.sp)
        }
        control()
    }
}

@Composable
private fun ToggleSetting(
    title: String,
    description: String,
    checked: Boolean,
    onCheckedChange: (Boolean) -> Unit,
    enabled: Boolean = true,
) {
    Row(Modifier.fillMaxWidth(), verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(14.dp)) {
        Column(Modifier.weight(1f), verticalArrangement = Arrangement.spacedBy(3.dp)) {
            Text(title, color = PrimaryText, fontSize = 13.sp, fontWeight = FontWeight.Medium)
            Text(description, color = MutedText, fontSize = 11.sp)
        }
        Checkbox(
            checked = checked,
            onCheckedChange = onCheckedChange,
            enabled = enabled,
            colors = CheckboxDefaults.colors(
                checkedColor = Accent,
                uncheckedColor = MutedText,
                checkmarkColor = PrimaryText,
            ),
        )
    }
}

@Composable
private fun SettingCell(label: String, value: String, onValueChange: (String) -> Unit, hint: String, modifier: Modifier = Modifier) {
    Column(modifier, verticalArrangement = Arrangement.spacedBy(5.dp)) {
        Text(label, color = PrimaryText, fontSize = 12.sp, fontWeight = FontWeight.Medium)
        BreezeTextField(value, onValueChange, Modifier.fillMaxWidth(), numeric = true)
        Text(hint, color = MutedText, fontSize = 10.sp)
    }
}

@Composable
private fun BreezeTextField(value: String, onValueChange: (String) -> Unit, modifier: Modifier = Modifier, numeric: Boolean = false) {
    val interaction = remember { MutableInteractionSource() }
    val focused by interaction.collectIsFocusedAsState()
    Box(
        modifier = modifier
            .height(38.dp)
            .background(InputBackground, RoundedCornerShape(4.dp))
            .border(1.dp, if (focused) Accent else PanelBorder, RoundedCornerShape(4.dp))
            .padding(horizontal = 10.dp, vertical = 8.dp),
        contentAlignment = Alignment.CenterStart,
    ) {
        BasicTextField(
            value = value,
            onValueChange = { next ->
                if (!numeric || next.all(Char::isDigit)) onValueChange(next)
            },
            modifier = Modifier.fillMaxWidth(),
            singleLine = true,
            interactionSource = interaction,
            textStyle = TextStyle(color = PrimaryText, fontSize = 13.sp),
            cursorBrush = SolidColor(Accent),
            keyboardOptions = KeyboardOptions(keyboardType = if (numeric) KeyboardType.Number else KeyboardType.Text),
        )
    }
}

@Composable
private fun StatusPill(text: String, tone: Color) {
    Surface(color = PanelAlt, shape = RoundedCornerShape(4.dp), border = BorderStroke(1.dp, PanelBorder)) {
        Text(text, modifier = Modifier.padding(horizontal = 10.dp, vertical = 6.dp), color = tone, fontSize = 10.sp, fontWeight = FontWeight.Bold)
    }
}

@Composable
private fun KeyPill(key: String, description: String) {
    Surface(color = PanelAlt, shape = RoundedCornerShape(4.dp), border = BorderStroke(1.dp, PanelBorder)) {
        Row(Modifier.padding(horizontal = 8.dp, vertical = 6.dp), horizontalArrangement = Arrangement.spacedBy(6.dp), verticalAlignment = Alignment.CenterVertically) {
            Text(key, color = Accent, fontWeight = FontWeight.Bold, fontSize = 12.sp)
            Text(description, color = MutedText, fontSize = 11.sp)
        }
    }
}

@Composable
private fun DiagnosticPath(label: String, path: String) {
    Column(Modifier.fillMaxWidth(), verticalArrangement = Arrangement.spacedBy(4.dp)) {
        Text(label, color = PrimaryText, fontSize = 12.sp, fontWeight = FontWeight.SemiBold)
        Surface(color = InputBackground, shape = RoundedCornerShape(4.dp), border = BorderStroke(1.dp, PanelBorder)) {
            Text(path, modifier = Modifier.fillMaxWidth().padding(10.dp), color = MutedText, fontSize = 11.sp)
        }
    }
}

@Composable
private fun BreezeActionButton(text: String, onClick: () -> Unit, primary: Boolean) {
    val colors = if (primary) {
        ButtonDefaults.buttonColors(containerColor = Accent, contentColor = PrimaryText)
    } else {
        ButtonDefaults.buttonColors(containerColor = PanelAlt, contentColor = PrimaryText)
    }
    Button(
        onClick = onClick,
        colors = colors,
        shape = RoundedCornerShape(4.dp),
        border = if (primary) null else BorderStroke(1.dp, PanelBorder),
    ) {
        Text(text, fontSize = 12.sp, fontWeight = FontWeight.Medium)
    }
}

@Composable
private fun FooterBar(
    status: String,
    canSave: Boolean,
    canReload: Boolean,
    onReload: () -> Unit,
    onSave: () -> Unit,
    onStop: () -> Unit,
    onClose: () -> Unit,
) {
    Row(
        modifier = Modifier.fillMaxWidth().background(Panel).padding(horizontal = 24.dp, vertical = 12.dp),
        verticalAlignment = Alignment.CenterVertically,
        horizontalArrangement = Arrangement.spacedBy(9.dp),
    ) {
        Text(status, modifier = Modifier.weight(1f), color = if (status.contains("Unsaved")) Accent else MutedText, fontSize = 11.sp)
        OutlinedButton(onClick = onReload, enabled = canReload, shape = RoundedCornerShape(4.dp), border = BorderStroke(1.dp, PanelBorder)) {
            Text("Reload", fontSize = 12.sp)
        }
        Button(onClick = onSave, enabled = canSave, colors = ButtonDefaults.buttonColors(containerColor = Accent, contentColor = PrimaryText), shape = RoundedCornerShape(4.dp)) {
            Text("Save settings", fontSize = 12.sp)
        }
        Button(onClick = onStop, enabled = canReload, colors = ButtonDefaults.buttonColors(containerColor = ErrorText, contentColor = PrimaryText), shape = RoundedCornerShape(4.dp)) {
            Text("Emergency stop", fontSize = 12.sp)
        }
        OutlinedButton(onClick = onClose, shape = RoundedCornerShape(4.dp), border = BorderStroke(1.dp, PanelBorder)) {
            Text("Close", fontSize = 12.sp)
        }
    }
}
