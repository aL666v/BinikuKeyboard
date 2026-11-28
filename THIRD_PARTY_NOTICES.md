## Biniku no Kaori English Patch — YounTL

- Project: [yountl/biniku](https://github.com/yountl/biniku)
- Maintainer/account shown by the upstream repository: **YounTL**
- Project description: English translation patch for *Biniku no Kaori ~Netori Netorare Yari Yarare~*.
- The upstream repository contains a compiled `d3d9.dll` and translated game resources. No explicit license file was visible in the repository when this integration snapshot was prepared.
- This project does not claim authorship of the upstream translation or caption binary.

### Caption DLL contribution — Cosetto

[Issue #1](https://github.com/yountl/biniku/issues/1) was opened by **Cosetto**, who attached `d3d9.zip` and wrote that the DLL should patch the four missing buttons. YounTL replied: “Thanks a lot for the help @Cosetto ! I've published a new release with this DLL!”

The maintainer of this project tested the upstream compiled binary after copying it and changing the copy's filename from `d3d9.dll` to `BinikuCaption.asi`.

### Backlog text-wrapping correction — Leticiel

**Leticiel** posted [issue comment #2137239081](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081), attached [`mes.zip`](https://github.com/yountl/biniku/files/15483856/mes.zip), and stated: “I fixed the text wrapping issues in the backlog.” This is a fix for the in-game message backlog's text wrapping, not a debug-log formatting change.

The attachment is a message/translation resource archive rather than source code for the ASI projects. It is credited and linked here but is not included in this source archive. No separate license for the attachment was identified; obtain it from the upstream issue and respect its contributor's terms.

## Kotlin / Compose Desktop and dependencies

The configuration application uses Kotlin/JVM, Jetpack Compose for Desktop, Compose Material 3, JNA, kotlinx-coroutines-swing, and Gradle. Each dependency remains subject to its own license and notices. Consult upstream project sites and dependency metadata for the versions resolved by Gradle.

## Breeze Dark palette

The GUI's palette values are based on KDE's Breeze Dark color scheme. The upstream Breeze color-scheme file is marked LGPL-2.0-or-later. This project uses palette values in its own Compose UI; it does not bundle KDE Plasma, Qt, KDE Frameworks, the Breeze Qt style, KDE artwork, or KDE icon assets.

## Runtime tools

- [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader) is required to load ASI plugins. Obtain a Win32 build compatible with this x86 game separately.
