# Changelog

## 1.0.0 — 2026-11-28

First public Windows release of BinikuKeyboard.

### Keyboard movement

- Native Win32 x86 ASI plugin for keyboard-driven exploration.
- W moves forward; A and D turn; S performs a 180-degree turnaround.
- F8 toggles movement; F12 stops movement immediately.
- Cautious movement uses timed input pulses and releases them automatically.
- Virtual cursor support keeps the Windows desktop pointer stationary during keyboard navigation.
- Focus-loss handling releases synthetic input. Physical-click takeover is configurable.

### Configuration utility

- Kotlin and Jetpack Compose Desktop configuration app.
- One scrollable page with Overview, Game, Movement, Input, and Diagnostics sections.
- Edits the same `controls.ini` settings used by the keyboard plugin.

### Caption translation

- Documented the known-tested method of copying the upstream caption DLL and renaming the copy to `BinikuCaption.asi`.
- Added a helper script that copies a local upstream DLL without modifying the original.
- Added an independent C++ caption source reimplementation. It remains experimental and has not yet been built and runtime-tested.

### Release contents

- Essential Windows archive.
- Windows archive with the configuration GUI.
- Source code, build scripts, credits, and third-party notices in the repository.

The upstream caption binary and Leticiel's `mes.zip` message resource are not redistributed because their licensing terms have not been established.
