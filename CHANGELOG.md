# Changelog

## Main-branch integration snapshot — 2026-11-28

This source archive consolidates the components developed for the Biniku no Kaori keyboard-control project and records the upstream caption/backlog contributions.

### BinikuKeyboard ASI

- Win32 x86 ASI plugin for keyboard-driven exploration.
- W: cautious forward step when safe approach is enabled.
- A/D: one timed 90-degree rotation step per fresh key press when cautious rotation is enabled.
- S: two-pulse 180-degree turnaround sequence.
- F8: movement enable/disable toggle.
- F12: emergency stop.
- Virtualized game cursor; physical desktop cursor remains stationary during keyboard movement.
- Shared `controls.ini` settings, reload support, diagnostics, focus-loss release handling, and optional physical-click takeover.

### Configuration utility

- Kotlin + Jetpack Compose Desktop GUI.
- Single vertically scrollable settings page.
- Overview, Game, Movement, Input, and Diagnostics section headings.
- Breeze Dark-inspired color palette.
- Shared INI format and synchronization mutex with the keyboard ASI.

### Caption support and upstream credits

- Added a separate Win32 x86 `BinikuCaption.ASI` source project that reimplements the four Inspection Mode caption buffer replacements without a Direct3D proxy. This source remains uncompiled and not runtime-tested; see its README and `docs/CAPTION_PORTING_NOTES.md`.
- Recorded the user-confirmed test of the original upstream `d3d9.dll` copied and renamed to `BinikuCaption.asi`; it works alongside the keyboard ASI through Ultimate ASI Loader.
- Credited **Cosetto** for supplying the caption DLL in upstream issue #1 and **YounTL** for acknowledging and publishing a release containing it.
- Credited **Leticiel** for the `mes.zip` backlog text-wrapping fix attached to issue comment #2137239081.
- Added a local helper script to copy and rename an upstream caption DLL without changing its contents. Neither upstream binary nor message-resource attachment is redistributed in this archive because no explicit redistribution license was identified.

This is an integrated source snapshot, not a tagged `1.0.0` release. See `docs/TESTING_STATUS.md` before using the caption source reimplementation in place of the tested upstream binary.
