# GalaxyCTR Development Roadmap

The areas of GalaxyCTR that need work, and what is being done in each. It gives contributors a
shared view of where help is useful. It sets no release dates, and not every item will ship.
Priorities change as testing finds new problems, so this file changes often.

Last updated: 27 December 2026.

**Contents**

1. [Project Status](#project-status)
2. [Stability and Compatibility](#stability-and-compatibility)
3. [Graphics and Rendering](#graphics-and-rendering)
4. [Performance and Memory](#performance-and-memory)
5. [Audio](#audio)
6. [Gameplay and Missing Features](#gameplay-and-missing-features)
7. [Builder and Development Tools](#builder-and-development-tools)
8. [Testing and Documentation](#testing-and-documentation)
9. [Contributing](#contributing)

---

## Project Status

GalaxyCTR 0.27.0 is an update of the Second Open Beta, for the New 3DS and the Old 3DS. The whole
game is there on both. The game's logic runs at 60 steps a second, and the port draws at most 30 frames a second.
The busiest areas, such as the Comet Observatory and Honeyhive Galaxy, run below full speed.

| | New 3DS | Old 3DS |
|---|---|---|
| **State** | public beta | experimental build |
| **Speed** | below full speed in the busiest areas | below full speed. About 14 frames a second at the Comet Observatory in the last test there. |
| **Off for now** | nothing | movies, bloom, objects' shadows, most particles, the sound's echo ([list](DETAILS.md#temporarily-off-on-the-old-3ds)) |
| **First priority** | full speed in the busiest areas | more speed, then the effects that are off |

What is reduced on both is in [DETAILS.md](DETAILS.md#reduced-on-both-consoles).

| Area | State |
|---|---|
| Game logic | Petari's code, compiled for the 3DS. The Wii build stays bit-identical. |
| Graphics | Drawn on the 3DS GPU without GX emulation. Effects the GPU cannot express are approximated ([HARDWARE_LIMITS.md](../platform/3ds/HARDWARE_LIMITS.md)). |
| Speed | The draws are sent to the GPU from a second CPU core: core 2 on the New 3DS, core 1 on the Old 3DS. Far planets and buildings use simplified models. Shadows and fur are drawn near the camera only. When the game falls far behind, fewer frames are drawn. |
| Audio | The game's sound code (JAudio2) decides what plays. The 3DS sound formats (NW4C) play it on the 3DS's own sound chip. |

## Stability and Compatibility

The game needs testing across every galaxy and mission. Work in this area:

- Reproduce and fix reported crashes and gameplay bugs.
- Check menus, saves, loading and transitions, including a game over and a return to the title.
- Test galaxies and missions on real hardware. An emulator does not show some console hangs.
- Test on the Old 3DS, Old 3DS XL and 2DS. Their build is new and experimental.
- Check each fix against older bugs so they do not return.

## Graphics and Rendering

For 0.27.0 the skies, planets, characters, bosses, effects, cutscenes and menus were drawn side by
side with the Wii game, and the differences found were fixed where the hardware allows. What stays
different is in [HARDWARE_LIMITS.md](../platform/3ds/HARDWARE_LIMITS.md).

- Investigate the rendering errors reported by testers.
- Improve lighting, shadows, transparency and effects.
- Effects that use indirect textures (water, heat haze) are approximated, since the 3DS GPU has
  no indirect stage. Better approximations are welcome.
- Test every change in more than one area of the game.

## Performance and Memory

Before changing code, find where the time goes. In a development build, with the line `profile=1` in
`sdmc:/smg/debug.txt`, the port writes to its log the time of each part of a frame (game logic,
draws, particles, layouts, audio). A release ignores that file, because the timers slow the game down.

- Bring the Comet Observatory and Honeyhive Galaxy to full speed.
- Old 3DS: more speed everywhere, starting from the busiest places.
- Old 3DS: turn the disabled effects on again when there is room for them: bloom, objects' shadows,
  3D particles and the sound's echo ([list](DETAILS.md#temporarily-off-on-the-old-3ds)). The movies
  are different. The Old 3DS has no video decoder for them.
- Move more work off the game's core. The draws and the sound mixing already run on another one:
  core 2 on the New 3DS, core 1 on the Old 3DS. Only part of core 1 is free for a game.
- Keep memory inside each console's budget (124 MB on the New 3DS, 96 MB on the Old 3DS), with the
  textures as large as it allows.
- Never make a scene slower than the last measured build. Each change is measured on the console.

## Audio

- A new sound engine plays the game's music and effects from the 3DS sound formats (NW4C,
  converted by [pysar-core](https://github.com/Ogu-99/pysar_backend)) on the 3DS's own audio
  chip. It is in every release since 0.25.0.
- The Old 3DS plays it without the echo.
- Its open work: the sound must match the Wii in busy scenes, where many sounds play at once.

## Gameplay and Missing Features

Some parts of the game may still behave differently from the Wii, or be missing.

- Record differences from the Wii version, with the galaxy, the mission and the steps.
- Reproduce issues in specific missions.
- Known: Miis deleted on the console stay in the game's file select.

## Builder and Development Tools

The builder makes the CIA files and the SD card's files from the user's own disc image, for the
New 3DS or the Old 3DS.

- Keep the builder working on Windows, Linux and macOS.
- Make the conversion faster, and clearer when something fails.
- Keep the converter updating only the files a release changes.

## Testing and Documentation

Good reports save development time. Include the console model (New or Old), the game's version, the
place in the game, the steps and the log ([CONTRIBUTING.md](CONTRIBUTING.md) says where to find it).

- Expand the test checklist.
- Keep setup and troubleshooting guides current.
- Document technical findings and known limits.
- Sort reports and link them to their issues.

## Contributing

You do not need to be a programmer to help. Testing, research, graphics investigation,
documentation and builder feedback all help. AI tools such as Claude Code or Codex are welcome,
as long as you test your changes on real hardware before you submit them.

To join the development team, apply in the Discord server's `#development-applications` channel
and follow its guidelines post. Before you start, read the [documentation](README.md), in
particular [DETAILS.md](DETAILS.md) and [CONTRIBUTING.md](CONTRIBUTING.md), and check the open
issues so work does not overlap.
