# BinikuCaption ASI source port — v0.1-dev

This folder contains an independent Win32 x86 ASI implementation of the four Inspection Mode caption replacements from the original *Biniku no Kaori* English patch.

## Important distinction

The project maintainer has separately tested the original upstream `d3d9.dll` after copying it and renaming the copy to `BinikuCaption.asi`; that exact binary worked with `BinikuKeyboard.asi` and DXVK. The upstream binary is attributed to the original patch contributors (see root `CREDITS.md`) and is not included in this repository because no explicit redistribution license was found.

The C++ source in this folder is a new reimplementation of the four data-buffer replacements. It is **not** the original proxy DLL. It has not yet been built with MSVC or runtime-tested on the maintainer's installation. Do not replace the known-working renamed upstream binary with a build from this source until the replacement has been tested separately.

## Behavior

At ASI initialization, the plugin validates the target process as the expected PE32/x86 `AI6WIN.exe` build, verifies all four original caption buffers, and then replaces only the four caption strings. It does not export or proxy Direct3D functions, load another `d3d9.dll`, or hook GDI text rendering.

The original upstream binary and this source port are different implementations. The upstream binary relies on its original proxy initialization; our source port directly applies the verified caption replacements from an ASI initialization path.

The backlog text-wrapping fix is a separate contribution by Leticiel, distributed upstream as the `mes.zip` attachment on [issue #1](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081). It is a message resource, not part of this C++ plugin.

The source port refuses to write if the executable fingerprint or expected caption bytes differ. It logs to `BinikuCaption.log` beside `AI6WIN.exe`.

## Build

Requirements:

- Visual Studio 2022 with Desktop development with C++.
- MSVC v143 x86 / Win32 tools and Windows SDK.

From the repository root, run `Build-ASIs-Release-Win32.bat` in a VS 2022 Developer Command Prompt, or open `BinikuMods.sln` and build **Release | Win32**.

Output: `build\Win32\Release\BinikuCaption.asi`.

## Test carefully

1. Back up the game directory and the known-working upstream caption binary.
2. Test this source-built plugin separately from the renamed upstream binary. Do not load both at once.
3. Check `BinikuCaption.log` for the executable fingerprint and four successful patch messages.
4. Enter Inspection Mode and verify all four captions, including the outside-window prompt.
5. Repeat with DXVK enabled.

See `../docs/CAPTION_PORTING_NOTES.md` for the verified offsets and `../docs/TESTING_STATUS.md` for the known runtime-test status.
