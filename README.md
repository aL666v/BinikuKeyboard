# BinikuKeyboard

A keyboard movement mod for **Biniku no Kaori** (AI6WIN), with optional Inspection Mode caption translation support.

## Download

Get the ready-to-use Windows builds from the [v1.0.0 release](https://github.com/aL666v/BinikuKeyboard/releases/tag/1.0.0):

- [Essential Windows build](https://github.com/aL666v/BinikuKeyboard/releases/download/1.0.0/BinikuKeyboard-1.0.0-Windows.rar)
- [Windows build with the configuration GUI](https://github.com/aL666v/BinikuKeyboard/releases/download/1.0.0/BinikuKeyboard-1.0.0-Windows-GUI.rar)

## Controls

| Key | Action |
| --- | --- |
| **W** | Move forward |
| **A / D** | Turn left / right |
| **S** | Turn around (180°) |
| **F8** | Enable or disable keyboard movement |
| **F12** | Emergency stop; press F8 to enable movement again |

Cautious movement sends a short input pulse for each new key press, then releases automatically. It does **not** detect interactive hotspots, so you can still enter Inspection Mode if you are already close to one.

The virtual cursor keeps the Windows pointer stationary while the game receives mouse input. Losing focus releases any held movement. Physical-click takeover can be configured in `controls.ini`.

## Installation

1. Extract one of the release archives.
2. Make sure a compatible **32-bit [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader)** is installed as `dinput8.dll` beside `AI6WIN.exe`. The loader is not included.
3. Put `BinikuKeyboard.asi` in a `scripts` folder beside `AI6WIN.exe`. Create the folder if needed.
4. Keep `controls.ini` beside `AI6WIN.exe`, not inside `scripts`. For a fresh setup, download [`controls.ini.example`](controls.ini.example), rename the copy to `controls.ini`, and place it beside `AI6WIN.exe`. Do not overwrite an existing configuration.
5. Launch the game.

The game folder should look like this:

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

The tested caption plugin uses the original caption DLL from the [YounTL English patch](https://github.com/yountl/biniku). The DLL is not included here because its redistribution terms are unclear.

To install a local copy, run this PowerShell helper from the repository folder:

```powershell
.\tools\Install-UpstreamCaptionASI.ps1 -SourceDll 'C:\Path\To\original-d3d9.dll' -GameDirectory 'D:\Path\To\Biniku no Kaori'
```

The helper copies the DLL to `scripts\BinikuCaption.asi` and leaves the original file untouched. Do not install another caption plugin at the same time; both options modify the same caption locations.

An independent C++ caption reimplementation is also documented, but it is experimental and has not been build- and runtime-tested. See [third-party notices](THIRD_PARTY_NOTICES.md) for attribution and licensing details.

## Configuration defaults

Cautious movement is enabled by default. These are the starting values in `controls.ini`:

```ini
[Approach]
SafeApproach=1
ForwardStepMs=90
SafeRotation=1
RotationStepMs=80
```

You can adjust the pulse durations to suit your preference.

## Source and build status

The GUI source and project documentation are included. However, the current `main` branch is missing the native `BinikuKeyboard.ASI/` and `BinikuCaption.ASI/` source folders referenced by `BinikuMods.sln`. As a result, the ASI plugins cannot currently be rebuilt from this checkout. The prebuilt Windows archives are available above.

## Credits and license

Original project code is licensed under the [MIT License](LICENSE). This license does not cover the game, third-party translation material, or upstream binaries.

See [CREDITS.md](CREDITS.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) for contributor credits and third-party terms.
