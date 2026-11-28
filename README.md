# BinikuKeyboard — A mod that adds keyboard inputs to Exploration mode in _Biniku no Kaori -Netori Netorare Yari Yarare-_

### Demo

[<iframe width="1280" height="720" src="//sendvid.com/embed/3dydo9ug" frameborder="0" allowfullscreen></iframe>](https://videos4.sendvid.com/4c/bd/3dydo9ug.mp4?validfrom=1795876566&validto=1795890966&rate=180k&hash=gXTyDwJ3vHxMDNTaB%2B8uqLWMkHo%3D)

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

- The original compiled `d3d9.dll` from the [YounTL English patch repository](https://github.com/yountl/biniku) copied and renamed to `BinikuCaption.asi`.

### Configuration utility

- Kotlin + Jetpack Compose Desktop.
- Breeze Dark-inspired color palette.
- One scrollable page containing Overview, Game, Movement, Input, and Diagnostics sections.
- Reads and writes to `controls.ini` config file.
- Uses the same Windows named mutex as the ASI configuration code.
- Preserves unknown INI sections, entries, and comments when saving.

## Installation

1. Extract Everything inside the archive to game's folder
2. Configure anything from the controls.ini file or the GUI. Your choice.

## Upstream translation contributions

The original caption DLL was contributed by **Cosetto** in [issue #1](https://github.com/yountl/biniku/issues/1); maintainer **YounTL** thanked Cosetto and stated that a new release had been published with the DLL. The backlog text-wrapping correction was contributed separately by **Leticiel** in [issue comment #2137239081](https://github.com/yountl/biniku/issues/1#issuecomment-2137239081), which includes the `mes.zip` attachment. See [CREDITS.md](CREDITS.md) and [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

The `mes.zip` attachment is a translation/message resource, not source code for this project. It is referenced and attributed but is not bundled in this source archive; no separate license for that attachment was identified. Obtain it from the upstream issue and use it according to its contributor's terms.

## Configuration and defaults

The example configuration is in [`controls.ini`](controls.ini.example). Important cautious-mode settings include:

```ini
[Approach]
SafeApproach=0
ForwardStepMs=90
SafeRotation=0
RotationStepMs=80
```

The exact durations are adjustable. Start with the defaults and tune gradually. Disabling cautious mode restores held movement for the relevant direction.

## License

Upstream binaries, game resources, or other dependencies sources; read [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) and [`CREDITS.md`](CREDITS.md).
