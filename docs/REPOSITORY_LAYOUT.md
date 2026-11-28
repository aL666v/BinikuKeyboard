# Repository components

- `BinikuKeyboard.ASI/`: tested C++ keyboard movement plugin source.
- `BinikuCaption.ASI/`: separate C++ source reimplementation of the four caption patches; still needs its own build/runtime verification.
- `BinikuKeyboard.Config/`: Kotlin / Jetpack Compose Desktop configuration utility, currently version 0.5.0.
- `Shared/`: native settings, INI synchronization, and window utility code shared by the keyboard ASI.
- `BinikuMods.sln`: combined Visual Studio solution for both native plugins.
- `Build-ASIs-Release-Win32.bat`: builds both ASI projects.
- `Build-Config-Portable-Windows.bat`: builds the Windows x64 Compose app image.
- `Build-All-Windows.bat`: sequential convenience build for the native ASIs and GUI.
- `controls.ini.example`: new-installation settings example. Do not use it to overwrite an existing user configuration.

- `tools/Install-UpstreamCaptionASI.ps1`: copies a locally obtained upstream DLL to `BinikuCaption.asi` and verifies the copy hash.
- `docs/UPSTREAM-TRANSLATION-CONTRIBUTIONS.md`: credits Cosetto, YounTL, and Leticiel.

## Game installation layout

Install the compiled plugins in `<GameDirectory>/scripts/`:

```text
<GameDirectory>/
├── AI6WIN.exe
├── dinput8.dll                 # Ultimate ASI Loader
├── d3d9.dll                    # DXVK, when used
├── controls.ini                # Keyboard ASI configuration
└── scripts/
    ├── BinikuKeyboard.asi
    └── BinikuCaption.asi
```

The native build outputs remain under `build/Win32/Release/`. `Build-ASIs-Release-Win32.bat` also copies both outputs into `build/GameInstall/scripts/` as a convenient staging folder. Copy the desired `.asi` files from that staged folder into the actual game's `scripts` folder. The game-root loader, DXVK DLL, and `controls.ini` are not moved into `scripts`.

## Loader compatibility

Ultimate ASI Loader documents `scripts` as a supported ASI plugin directory. Its default `LoadFromScriptsOnly=0` scans both the loader folder and supported plugin folders, including `scripts`. The exact Biniku deployment in this folder should still be confirmed with a quick launch test after moving the two ASIs.
