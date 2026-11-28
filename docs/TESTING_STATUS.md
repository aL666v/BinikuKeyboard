# Testing status

## Confirmed by the project maintainer in the target game

- `BinikuKeyboard.asi` loads through Ultimate ASI Loader.
- W performs one cautious forward step per press and releases automatically.
- A and D perform one cautious rotation step per fresh press and release automatically.
- S performs the 180-degree turnaround sequence.
- F8 cancels/toggles movement as designed.
- F12 performs the emergency stop and requires re-enabling.
- The desktop mouse cursor remains stationary; keyboard navigation does not depend on physical mouse movement.
- The Kotlin/Jetpack Compose Desktop GUI builds and runs on the maintainer's Windows installation, edits the settings correctly, and uses the expected one-page section layout.
- The original upstream caption `d3d9.dll`, copied and renamed to `BinikuCaption.asi`, loads alongside `BinikuKeyboard.asi`; Inspection Mode translations work.

## Not yet confirmed

- The independent C++ `BinikuCaption.ASI` source reimplementation in this repository has not yet been built with MSVC or runtime-tested. Build and test it separately before replacing the known-working renamed upstream binary.
- The `mes.zip` backlog text-wrapping resource supplied by Leticiel is identified and credited, but its attachment contents have not been independently inspected as part of this source archive.
- A clean-machine build of the combined `BinikuMods.sln` and a clean Gradle build from this consolidated directory have not been performed in this environment.

## Caption source port safety checks

The source implementation checks the executable's PE32/x86 identity, timestamp, image base, image size, and all four destination byte sequences before writing. If the running executable does not match the expected build, it should refuse to patch. These checks reduce the risk of modifying an unsupported game executable but do not replace runtime testing and a game backup.

## Recommended final release verification

1. Build both ASI source projects using `Build-ASIs-Release-Win32.bat` from a VS 2022 Developer Command Prompt.
2. Build the Compose app using `Build-Config-Portable-Windows.bat` with a 64-bit JDK 21.
3. Test the known-good caption-binary rename path and the source-built caption port separately; do not have both trying to patch the same four addresses at once.
4. Test that the loader discovers both plugins from the game's `scripts` folder and that keyboard movement and captions work together.
5. Verify that a pre-existing `controls.ini` is preserved and that the example file is used only for a new installation.
6. Keep a copy of the original upstream caption DLL and game directory before testing changes.
