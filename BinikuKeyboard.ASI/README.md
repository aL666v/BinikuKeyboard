# BinikuKeyboard ASI

Native Win32 x86 ASI plugin for keyboard-driven exploration in *Biniku no Kaori*.

The main repository [README](../README.md) explains installation, controls, configuration, and building the project.

Build this component from the repository root using `Build-ASIs-Release-Win32.bat` in a Visual Studio 2022 Developer Command Prompt, or open `BinikuMods.sln` and build **Release | Win32**.

Output: `build\Win32\Release\BinikuKeyboard.asi`.

Cautious movement uses timed input pulses rather than automatic hotspot detection.
