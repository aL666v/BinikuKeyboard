# Repository layout

## Main components

- `BinikuKeyboard.ASI/`: tested C++ keyboard-movement plugin source (Win32 x86).
- `BinikuCaption.ASI/`: experimental C++ reimplementation of the four Inspection Mode caption patches (Win32 x86).
- `BinikuKeyboard.Config/`: Kotlin and Jetpack Compose Desktop configuration utility (Windows x64).
- `Shared/`: native configuration, INI synchronization, and window utilities shared by the keyboard plugin.
- `BinikuMods.sln`: Visual Studio solution for both native ASI projects.
- `Build-ASIs-Release-Win32.bat`: builds both native projects and stages the plugins.
- `Build-Config-Portable-Windows.bat`: builds the portable Windows GUI.
- `Build-All-Windows.bat`: runs both build scripts.
- `controls.ini.example`: starter configuration for a new installation.
- `tools/Install-UpstreamCaptionASI.ps1`: copies a locally obtained upstream caption DLL to `scripts/BinikuCaption.asi` and verifies the copy hash.

## Build output

The native projects output to `build/Win32/Release/`. The ASI build script also stages both plugins in `build/GameInstall/scripts/`.

The GUI app image is created under `BinikuKeyboard.Config/build/compose/binaries/main/app/`.

Build products and local game configuration are ignored by Git. The two `.ASI` source directories are explicitly kept in version control even though their names match the compiled-plugin ignore pattern.

## Game installation layout

Keep the loader and configuration in the game folder. Put the plugins in its `scripts` subfolder:

```text
<GameDirectory>/
├── AI6WIN.exe
├── dinput8.dll                 # 32-bit Ultimate ASI Loader
├── controls.ini                # Keyboard plugin settings
└── scripts/
    ├── BinikuKeyboard.asi
    └── BinikuCaption.asi       # Optional caption plugin
```

Ultimate ASI Loader documents `scripts` as a supported plugin directory. See its [usage instructions](https://github.com/ThirteenAG/Ultimate-ASI-Loader#usage). Do not move `dinput8.dll` or `controls.ini` into `scripts`.
