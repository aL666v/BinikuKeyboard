# BinikuKeyboard ASI

Native Win32 x86 ASI plugin for keyboard-driven exploration in Biniku no Kaori.

The main repository README covers installation, build requirements, movement behavior, the caption plugin options, DXVK compatibility, and the combined project layout.

Build this component using the root `BinikuMods.sln` or `Build-ASIs-Release-Win32.bat`. The output is `build\Win32\Release\BinikuKeyboard.asi`.

The movement source is carried forward from the maintainer-tested v0.4-dev7 baseline. Cautious movement uses timed steps rather than automatic hotspot detection.
