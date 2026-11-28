# Credits

## Original English translation patch and caption support

Thanks to **YounTL** for maintaining the [Biniku no Kaori English Patch](https://github.com/yountl/biniku) and publishing the patch resources.

- **Cosetto** — contributed the original compiled caption-patching `d3d9.dll` through [issue #1](https://github.com/yountl/biniku/issues/1). YounTL acknowledged the contribution and stated that a new patch release included the DLL. In this project, the tested compatibility procedure is to copy that upstream binary and rename the copy to `BinikuCaption.asi`; its bytes are not modified.
- **Leticiel** — contributed the [backlog text-wrapping correction](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081) and attached `mes.zip`. This is a message/translation resource contribution, not code from the BinikuKeyboard ASI implementation.

This project does not claim authorship of the upstream translation strings, caption DLL, or backlog resource fix. Their rights and licensing remain with their respective contributors/rightsholders.

## Loader and graphics compatibility

- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) by its respective contributors.
- [DXVK](https://github.com/doitsujin/dxvk) by its respective contributors.

## GUI references and dependencies

The Compose Desktop GUI's Breeze Dark visual palette was informed by KDE's Breeze Dark color scheme. Kotlin, Jetpack Compose, Compose Material 3, JNA, kotlinx-coroutines-swing, and Gradle are third-party projects; see `THIRD_PARTY_NOTICES.md`.

## Project implementation

BinikuKeyboard's keyboard input, virtual cursor integration, settings handling, Compose configuration utility, and the experimental caption ASI source reimplementation were developed as part of this project. The MIT license in the repository root applies to original project-authored code only, subject to the exclusions in `THIRD_PARTY_NOTICES.md`.
