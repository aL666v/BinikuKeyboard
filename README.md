# BinikuKeyboard

A keyboard movement mod for **Biniku no Kaori** (AI6WIN), with an optional configuration GUI and Inspection Mode caption support.

## Download

Download the ready-to-use Windows builds from the [v1.0.0 release](https://github.com/aL666v/BinikuKeyboard/releases/tag/1.0.0):

- [Essential Windows build](https://github.com/aL666v/BinikuKeyboard/releases/download/1.0.0/BinikuKeyboard-1.0.0-Windows.rar)
- [Windows build with GUI](https://github.com/aL666v/BinikuKeyboard/releases/download/1.0.0/BinikuKeyboard-1.0.0-Windows-GUI.rar)

## Controls

| Key | Action |
| --- | --- |
| **W** | Move forward |
| **A / D** | Turn left / right |
| **S** | Turn around (180°) |
| **F8** | Enable or disable keyboard movement |
| **F12** | Emergency stop; press F8 to enable movement again |

Cautious movement sends a short input pulse for each new key press, then releases automatically. It does **not** detect interactive hotspots, so a step can still enter Inspection Mode if you are already close to one.

The virtual cursor keeps the Windows pointer stationary while the game receives mouse input. Losing focus releases synthetic input. Physical-click takeover can be configured in `controls.ini`.

## Installation

1. Back up your game folder and any existing `controls.ini`.
2. Install a compatible **32-bit [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader)** as `dinput8.dll` beside `AI6WIN.exe`. The loader is not included.
3. Put `BinikuKeyboard.asi` in a `scripts` folder beside `AI6WIN.exe`. Create the folder if needed.
4. Keep `controls.ini` beside `AI6WIN.exe`, not inside `scripts`. For a new setup, copy [`controls.ini.example`](controls.ini.example), rename the copy to `controls.ini`, and place it beside the game executable. Do not overwrite an existing configuration.
5. Launch the game.

Your game folder should look like this:

```text
Biniku no Kaori/
├── AI6WIN.exe
├── dinput8.dll
├── controls.ini
└── scripts/
    └── BinikuKeyboard.asi
```

## Configuration GUI

The optional GUI edits the same `controls.ini` file used by the mod. Open it, choose **Locate AI6WIN.exe** to select your game folder, then adjust and save your settings.

The GUI is included in the second release archive.

## Optional caption translation

The known-tested caption option uses the original compiled DLL from the [YounTL English patch](https://github.com/yountl/biniku), copied and renamed to `BinikuCaption.asi`. The DLL is not included here because its redistribution terms are unclear.

To install a local copy, run this helper from the repository folder:

```powershell
.\tools\Install-UpstreamCaptionASI.ps1 -SourceDll 'C:\Path\To\original-d3d9.dll' -GameDirectory 'D:\Path\To\Biniku no Kaori'
```

The helper copies the DLL to `scripts\BinikuCaption.asi` and leaves the original untouched. Do not install another caption plugin at the same time; both options modify the same caption locations.

An independent C++ caption reimplementation is also included in the source tree, but it is experimental and has not yet been built and runtime-tested. See [third-party notices](THIRD_PARTY_NOTICES.md) for attribution and licensing details.

## Build from source

**Native ASI plugins:** use Visual Studio 2022 with the **Desktop development with C++** workload, the MSVC v143 Win32 toolset, and a Windows SDK. From a VS 2022 Developer Command Prompt at the repository root, run:

```bat
Build-ASIs-Release-Win32.bat
```

The plugins are created under `build\Win32\Release\` and copied to `build\GameInstall\scripts\`. The independent caption source reimplementation is experimental; building it does not mean it has been validated in-game.

**Configuration GUI:** use a 64-bit JDK 21 and run:

```bat
Build-Config-Portable-Windows.bat
```

The portable app image is created under `BinikuKeyboard.Config\build\compose\binaries\main\app\`. Keep the complete `app` folder together when moving it.

## Credits and license

Original project-authored code is licensed under the [MIT License](LICENSE). This does not cover the game, third-party translation material, upstream binaries, or other dependencies.

See [CREDITS.md](CREDITS.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for contributor credits and third-party terms.
