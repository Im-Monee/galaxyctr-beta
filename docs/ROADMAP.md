# GalaxyCTR Development Roadmap

The areas of GalaxyCTR that need work, and what is being done in each. It gives contributors a
shared view of where help is useful. It sets no release dates, and not every item will ship.
Priorities change as testing finds new problems, so this file changes often.

Last updated: 18 December 2026.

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

GalaxyCTR is a public beta for the New Nintendo 3DS family. The whole game can be played. The
target is 30 FPS, as on the Wii. The busiest areas, such as the Comet Observatory and Honeyhive
Galaxy, still run below it.

| Area | State |
|---|---|
| Game logic | Petari's code, compiled for the 3DS. The Wii build stays bit-identical. |
| Graphics | Drawn on the 3DS GPU without GX emulation. Effects the GPU cannot express are approximated ([HARDWARE_LIMITS.md](../platform/3ds/HARDWARE_LIMITS.md)). |
| Speed | The draws run on CPU core 2. Volume shadows and fur are drawn near the camera only. When the game falls far behind, fewer frames are drawn. |
| Audio | The game's sound code (JAudio2) decides what plays. The 3DS sound formats (NW4C) play it on the 3DS's own sound chip. |
| Consoles | New 3DS, New 3DS XL and New 2DS XL only ([why](DETAILS.md#11-new-3ds-only)). |

## Stability and Compatibility

The game needs testing across every galaxy and mission. Work in this area:

- Reproduce and fix reported crashes and gameplay bugs.
- Check menus, saves, loading and transitions, including a game over and a return to the title.
- Test galaxies and missions on real hardware. An emulator does not show some console hangs.
- Check each fix against older bugs so they do not return.

## Graphics and Rendering

The 3DS version still differs from the Wii game in places. The work is to find each difference
and fix it where the hardware allows.

- Investigate rendering errors reported by testers. Open examples: the glass dome of the
  Observatory's Terrace, a seam in Good Egg's secret room.
- Improve lighting, shadows, transparency and effects.
- Effects that use indirect textures (water, heat haze) are approximated, since the 3DS GPU has
  no indirect stage. Better approximations are welcome.
- Test every change in more than one area of the game.

## Performance and Memory

Before changing code, find where the time goes. The port writes a periodic log with the time of
each part of a frame (game logic, draws, particles, layouts, audio).

- Bring the Comet Observatory and Honeyhive Galaxy to full speed.
- Move more work off the game's core. The draws and the sound mixing already run on core 2.
- Keep memory inside the New 3DS's budget, with the textures as large as it allows.
- Never make a scene slower than the last measured build. Each change is measured on the console.

## Audio

- A new sound engine plays the game's music and effects from the 3DS sound formats (NW4C,
  converted by [pysar-core](https://github.com/Ogu-99/pysar_backend)) on the 3DS's own audio
  chip. It is in every release since 0.25.0.
- Its open work: the sound must match the Wii in busy scenes, where many sounds play at once.

## Gameplay and Missing Features

Some parts of the game may still behave differently from the Wii, or be missing.

- Record differences from the Wii version, with the galaxy, the mission and the steps.
- Reproduce issues in specific missions.
- Known: Miis deleted on the console stay in the game's file select.

## Builder and Development Tools

The builder makes the CIA and the SD card's files from the user's own disc image.

- Keep the builder working on Windows, Linux and macOS.
- Make the conversion faster, and clearer when something fails.
- Keep the converter updating only the files a release changes.

## Testing and Documentation

Good reports save development time. Include the console model, the place in the game, the steps
and the log ([CONTRIBUTING.md](CONTRIBUTING.md) says where to find it).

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
