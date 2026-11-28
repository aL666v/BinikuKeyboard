import org.gradle.api.tasks.bundling.Jar
import org.jetbrains.compose.desktop.application.dsl.TargetFormat

plugins {
    kotlin("jvm") version "2.4.21"
    id("org.jetbrains.kotlin.plugin.compose") version "2.4.21"
    id("org.jetbrains.compose") version "1.12.2"
}

group = "com.biniku"
version = "0.5.0"

kotlin {
    jvmToolchain(21)
}

dependencies {
    // Windows x64 Compose Desktop runtime, matching the supplied reference project.
    implementation("org.jetbrains.compose.desktop:desktop-jvm-windows-x64:1.12.2")
    implementation("org.jetbrains.compose.material3:material3:1.12.0-alpha03")
    implementation("net.java.dev.jna:jna:5.19.1")
    implementation("org.jetbrains.kotlinx:kotlinx-coroutines-swing:1.11.0")

    testImplementation(kotlin("test-junit5"))
    testRuntimeOnly("org.junit.jupiter:junit-jupiter-engine:6.1.3")
}

compose.desktop {
    application {
        mainClass = "com.biniku.config.MainKt"
        nativeDistributions {
            targetFormats(TargetFormat.Exe)
            packageName = "BinikuKeyboardConfig"
            packageVersion = "0.5.0"
            description = "Configuration utility for the BinikuKeyboard ASI plugin"
            vendor = "BinikuKeyboard Project"
            modules("java.desktop", "java.logging", "jdk.unsupported", "jdk.charsets")
            windows {
                menuGroup = "BinikuKeyboard"
                shortcut = true
                perUserInstall = true
                upgradeUuid = "2F8B8D84-0C2B-45D6-9B4C-A063D7B8B507"
            }
        }
    }
}

tasks.test {
    useJUnitPlatform()
}


// JNA uses native access for Windows DWM title-bar integration.
tasks.withType<Jar>().configureEach {
    manifest.attributes["Enable-Native-Access"] = "ALL-UNNAMED"
}
