# BinikuKeyboard — A mod that adds keyboard movement support to _Biniku no Kaori -Netori Netorare Yari Yarare-_ / _Scent of Seductive Flesh_

A source repository for keyboard-driven exploration and Inspection Mode caption support for **Biniku no Kaori** (AI6WIN engine).

This main-branch integration snapshot combines the native x86 keyboard ASI, a separate caption ASI source reimplementation, and the Kotlin / Jetpack Compose Desktop configuration utility. It is a source snapshot, **not yet a tagged `1.0.0` release**.

## Features

### Keyboard movement (`BinikuKeyboard.asi`)

- **W** — forward movement. With cautious approach enabled, each fresh press produces one timed forward step and releases automatically.
- **A / D** — rotate left / right. With cautious rotation enabled, each fresh press produces one timed rotation step and releases automatically.
- **S** — performs a two-pulse 180-degree turnaround.
- **F8** — toggle keyboard movement on/off. Disabling movement releases synthetic input and cancels pending actions.
- **F12** — emergency stop. Re-enable with F8.
- Virtual cursor integration keeps the Windows desktop cursor stationary while the game receives the required mouse messages.
- Optional physical-click takeover is configurable. Physical mouse movement is not used for the virtual cursor movement path.
- Focus-loss handling releases synthetic input.

Cautious movement is based on timed pulses, **not automatic game-hotspot detection**. A step can still enter Inspection Mode if the player is already close enough to an interactive hotspot.

### Caption translation (`BinikuCaption.asi`)

There are two distinct ways to use the captions:

1. **Known-tested upstream binary rename:** the original compiled `d3d9.dll` from the [YounTL English patch repository](https://github.com/yountl/biniku) can be copied and renamed to `BinikuCaption.asi`. The binary itself is not recompiled or modified. The project maintainer tested this renamed copy with `BinikuKeyboard.asi`, Ultimate ASI Loader, and DXVK; all worked together. See [third-party notices](THIRD_PARTY_NOTICES.md) and the helper script under `tools/`.
2. **Independent source reimplementation:** `BinikuCaption.ASI/` contains a separate C++ implementation of the four caption buffer replacements. It does not proxy Direct3D. This source reimplementation has **not** yet been built with MSVC or runtime-tested, so it should be treated as experimental until it passes the test procedure in `BinikuCaption.ASI/README.md`.

The upstream repository does publish a compiled `d3d9.dll`, but no source code or explicit license was found. The binary is therefore not embedded in this repository. Attribution does not itself grant redistribution permission. The helper script copies a local upstream binary supplied by the user and renames only its destination filename; it leaves the source copy intact.

### Configuration utility

- Kotlin + Jetpack Compose Desktop.
- Breeze Dark-inspired color palette.
- One scrollable page containing Overview, Game, Movement, Input, and Diagnostics sections.
- Reads and writes the same `controls.ini` keys as the keyboard ASI.
- Uses the same Windows named mutex as the ASI configuration code.
- Preserves unknown INI sections, entries, and comments when saving.

## Repository layout

```text
BinikuKeyboard-main/
├── BinikuKeyboard.ASI/       # Native keyboard movement plugin (C++ / Win32 x86)
├── BinikuCaption.ASI/        # Experimental caption patch source reimplementation
├── BinikuKeyboard.Config/    # Kotlin / Compose Desktop GUI (Windows x64)
├── Shared/                   # Shared native configuration and window utilities
├── tools/                    # Helper to stage the upstream caption binary locally
├── docs/                     # Porting, attribution, and test-status notes
├── BinikuMods.sln            # Builds both native ASI source projects
├── Build-ASIs-Release-Win32.bat
├── Build-Config-Portable-Windows.bat
├── Build-All-Windows.bat
├── controls.ini.example
├── LICENSE                   # MIT for original project-authored code only
├── CREDITS.md
└── THIRD_PARTY_NOTICES.md
```

## Requirements

### Native ASI plugins

- Windows 10/11.
- Visual Studio 2022 with **Desktop development with C++**.
- MSVC v143 x86 / Win32 toolset and a Windows SDK.
- A compatible **32-bit Ultimate ASI Loader** build at runtime.

### Configuration utility

- Windows 10/11 x64.
- 64-bit JDK 21.
- Internet access for the first Gradle/dependency download. The included Gradle bootstrap verifies the downloaded Gradle distribution checksum.

The game executable and ASI plugins are 32-bit. The Compose configuration utility is a separate 64-bit Windows application.

## Build

### Build both native ASI source projects

Open a **Visual Studio 2022 Developer Command Prompt** at the repository root and run:

```bat
Build-ASIs-Release-Win32.bat
```

Or open `BinikuMods.sln`, select **Release | Win32**, and build the solution.

Outputs:

```text
build\Win32\Release\BinikuKeyboard.asi
build\Win32\Release\BinikuCaption.asi
```

The source-built `BinikuCaption.asi` is experimental and has not yet been validated as equivalent to the upstream binary rename. After a successful native build, both plugins are also staged under `build/GameInstall/scripts/` for convenient copying.

### Build the Compose Desktop configuration utility

Run:

```bat
Build-Config-Portable-Windows.bat
```

The self-contained Windows app image is created under:

```text
BinikuKeyboard.Config\build\compose\binaries\main\app
```

Keep the complete `app` directory together when moving or distributing the portable GUI.

### Build all source components

With both the VS 2022 build tools and JDK 21 available, run:

```bat
Build-All-Windows.bat
```

## Installation

1. Make a backup of the game directory and any existing `controls.ini`.
2. Install a compatible **Win32** Ultimate ASI Loader as `dinput8.dll` beside `AI6WIN.exe`. The loader itself is not included.
3. Create a `scripts` folder beside `AI6WIN.exe` if it does not already exist, then copy the built `BinikuKeyboard.asi` into it as `scripts/BinikuKeyboard.asi`. Ultimate ASI Loader supports loading plugins from this folder; see the [loader usage documentation](https://github.com/ThirteenAG/Ultimate-ASI-Loader#usage).
4. Copy `controls.ini.example` to `controls.ini` only for a new configuration. Preserve an existing `controls.ini` if it contains your preferred settings.
5. Install one caption option:

   **Option A — tested upstream binary rename:** obtain the original `d3d9.dll` from [yountl/biniku](https://github.com/yountl/biniku). Use the supplied helper to copy and rename a local copy:

   ```powershell
   .\tools\Install-UpstreamCaptionASI.ps1 -SourceDll 'C:\Path\To\original-d3d9.dll' -GameDirectory 'D:\Path\To\Biniku no Kaori'
   ```

   The helper creates `scripts/BinikuCaption.asi` (and creates the `scripts` folder if needed); it does not alter or delete the source DLL and does not overwrite an existing `BinikuCaption.asi` unless `-Force` is supplied. The exact upstream file has no explicit license in the original repository, so obtain and use it according to the rights holder's terms. It is not redistributed here.

   **Option B — experimental source port:** build `BinikuCaption.ASI/` and copy `build\Win32\Release\BinikuCaption.asi` into the game's `scripts/` folder. Test it separately before relying on it.

6. Do not install both caption options simultaneously. They patch the same caption locations.
7. If using DXVK, keep DXVK's own `d3d9.dll` in the game root. Ultimate ASI Loader remains as `dinput8.dll` in the game root; both Biniku plugins live under `scripts/`. Keep `controls.ini` in the game root. Do not replace DXVK's DLL.
8. Build or copy the configuration utility and use **Locate AI6WIN.exe** to select the game directory when necessary.

## Upstream translation contributions

The original caption DLL was contributed by **Cosetto** in [issue #1](https://github.com/yountl/biniku/issues/1); maintainer **YounTL** thanked Cosetto and stated that a new release had been published with the DLL. The backlog text-wrapping correction was contributed separately by **Leticiel** in [issue comment #2137239081](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081), which includes the `mes.zip` attachment. See [CREDITS.md](CREDITS.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The `mes.zip` attachment is a translation/message resource, not source code for this project. It is referenced and attributed but is not bundled in this source archive; no separate license for that attachment was identified. Obtain it from the upstream issue and use it according to its contributor's terms.

## Configuration and defaults

The example configuration is in [`controls.ini.example`](controls.ini.example). Important cautious-mode settings include:

```ini
[Approach]
SafeApproach=1
ForwardStepMs=90
SafeRotation=1
RotationStepMs=80
```

The exact durations are adjustable. Start with the defaults and tune gradually. Disabling cautious mode restores held movement for the relevant direction.

## Compatibility and limitations

- Target: the verified 32-bit `AI6WIN.exe` build described in `docs/CAPTION_PORTING_NOTES.md` for the caption source reimplementation.
- The caption source port refuses to patch when the executable fingerprint or expected caption bytes do not match.
- The tested renamed upstream caption binary and keyboard ASI were confirmed to work together under DXVK.
- Timed movement pulses do not detect or predict hotspot boundaries.
- No game executable, game resource archive, Ultimate ASI Loader binary, or DXVK binary is included.
- The upstream caption binary and Leticiel's `mes.zip` attachment are not included because their redistribution terms have not been established.

See [`docs/TESTING_STATUS.md`](docs/TESTING_STATUS.md) for the distinction between user-confirmed runtime tests and remaining source-port verification.

## License

Original project-authored code is available under the MIT License in [`LICENSE`](LICENSE). This does not apply to third-party translation content, upstream binaries, game resources, or other dependencies; read [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and [`CREDITS.md`](CREDITS.md).
