package com.biniku.config

import java.nio.file.Files
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

class ControlsConfigTest {
    @Test
    fun missingFileLoadsSafeDefaults() {
        val folder = Files.createTempDirectory("biniku-config-test")
        val settings = ControlsConfig.load(folder.resolve("controls.ini"))
        assertEquals("Scent of Seductive Flesh", settings.windowTitle)
        assertTrue(settings.safeApproach)
        assertTrue(settings.safeRotation)
        assertEquals(90, settings.forwardStepMs)
        assertEquals(80, settings.rotationStepMs)
        assertEquals(false, settings.mouseClickTakeover)
    }

    @Test
    fun saveUpdatesKnownKeysAndKeepsUnrelatedIniContent() {
        val folder = Files.createTempDirectory("biniku-config-test")
        val ini = folder.resolve("controls.ini")
        Files.writeString(
            ini,
            "; user comment\n[General]\nEnabled=1\n[Custom]\nKeepMe=untouched\n[Input]\nLeftX=100\n",
        )
        val before = ControlsConfig.load(ini)
        ControlsConfig.save(ini, before.copy(leftX = 120, mouseClickTakeover = false, rotationStepMs = 95))
        val written = Files.readString(ini)
        assertTrue(written.contains("; user comment"))
        assertTrue(written.contains("[Custom]\nKeepMe=untouched"))
        assertTrue(written.contains("LeftX=120"))
        assertTrue(written.contains("MouseClickTakeover=0"))
        assertTrue(written.contains("RotationStepMs=95"))
        assertEquals(120, ControlsConfig.load(ini).leftX)
    }

    @Test
    fun enabledOnlySaveDoesNotRewriteOtherValues() {
        val folder = Files.createTempDirectory("biniku-config-test")
        val ini = folder.resolve("controls.ini")
        ControlsConfig.save(ini, BinikuSettings(leftX = 110, safeRotation = false))
        ControlsConfig.saveEnabled(ini, false)
        val reread = ControlsConfig.load(ini)
        assertEquals(false, reread.enabled)
        assertEquals(110, reread.leftX)
        assertEquals(false, reread.safeRotation)
    }
}
