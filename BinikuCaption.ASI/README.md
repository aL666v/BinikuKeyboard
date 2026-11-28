# BinikuCaption ASI source reimplementation — experimental

This folder contains an independent Win32 x86 ASI implementation of the four Inspection Mode caption replacements from the original *Biniku no Kaori* English patch.

## Important distinction

The maintainer has tested the original upstream `d3d9.dll` after copying it and renaming the copy to `BinikuCaption.asi`. That binary loaded alongside `BinikuKeyboard.asi` through Ultimate ASI Loader, and the Inspection Mode captions worked.

The C++ source in this folder is a separate reimplementation of the four caption-buffer replacements. It is **not** the original proxy DLL and has not yet been built with MSVC or runtime-tested. Do not replace the known-working upstream binary with a build from this source until the source-built plugin has been tested separately.

The upstream DLL is attributed to its original contributors (see the root [CREDITS.md](../CREDITS.md)), but it is not included because no explicit redistribution license was found.

## Behavior

At ASI initialization, the plugin checks that the running process matches the expected PE32/x86 `AI6WIN.exe` build and verifies the four original caption buffers before replacing them. If the executable fingerprint or expected bytes do not match, it refuses to patch.

This source port does not export or proxy Direct3D functions, load another `d3d9.dll`, or hook GDI text rendering. It applies only the four caption replacements.

The backlog text-wrapping fix is a separate contribution by Leticiel, distributed upstream as the `mes.zip` attachment on [issue #1](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081). That message resource is not part of this C++ plugin.

The plugin writes diagnostics to `BinikuCaption.log` beside `AI6WIN.exe`.

## Build

Requirements:

- Visual Studio 2022 with **Desktop development with C++**.
- MSVC v143 x86 / Win32 tools and a Windows SDK.

From the repository root, run `Build-ASIs-Release-Win32.bat` in a VS 2022 Developer Command Prompt, or open `BinikuMods.sln` and build **Release | Win32**.

Output: `build\Win32\Release\BinikuCaption.asi`.

## Test carefully

1. Back up the game folder and the known-working upstream caption binary.
2. Remove or move the other caption plugin before testing this source-built version. Do not load both at once.
3. Check `BinikuCaption.log` for the executable fingerprint and the four patch results.
4. Enter Inspection Mode and verify all four captions.
5. Check that the game remains stable after leaving Inspection Mode.

See [CAPTION_PORTING_NOTES.md](../docs/CAPTION_PORTING_NOTES.md) for the verified offsets and [TESTING_STATUS.md](../docs/TESTING_STATUS.md) for the current test status.
