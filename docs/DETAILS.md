# GalaxyCTR: Design Details

How the port is built, and why, for someone who has never seen the code. If a design question
is not answered here, report it.

**Contents**

1. [What This Is](#1-what-this-is)
2. [AI Use](#2-ai-use)
3. [The Wii Build Stays Identical](#3-the-wii-build-stays-identical)
4. [2 Worlds: Game and Host](#4-2-worlds-game-and-host)
5. [Graphics Without GX](#5-graphics-without-gx)
6. [Game Files](#6-game-files)
7. [The Wii SDK, Replaced](#7-the-wii-sdk-replaced)
8. [The Builder and Its Updates](#8-the-builder-and-its-updates)
9. [Reading the Code](#9-reading-the-code)
10. [Repository Map](#10-repository-map)
11. [New 3DS and Old 3DS](#11-new-3ds-and-old-3ds)
12. [Known Compromises](#12-known-compromises)

---

## 1. What This Is

| It is | It is not |
|---|---|
| A homebrew native port of *Super Mario Galaxy* (USA, `RMGE01`) for the New 3DS and, as an experimental build, the Old 3DS. | A project of SMGCommunity, or endorsed by them. |
| Built on [Petari](https://github.com/SMGCommunity/Petari). The game's logic is Petari's C++, compiled for the 3DS's ARM CPU. | An emulator. No Wii machine code or GPU command is interpreted while the game runs. |
| | A source of game data. No texture, model, sound or code from the disc is in this repository or in the CIA. |

> [!IMPORTANT]
> Petari is written by hand and does not accept AI-generated contributions. This port is a
> separate project. Nothing from it has been or will be sent to Petari.

## 2. AI Use

The port's own code is written by an AI assistant (Claude Code). That covers `platform/3ds/`,
`tools/` and the `#ifdef __3DS__` branches in the decompiled sources. I direct the work, decide
what is acceptable and test the builds on real hardware. I am not a programmer.

Since I cannot vouch for the code line by line, the project relies on checks that do not depend
on trusting its author:

| Check | What it guarantees |
|---|---|
| **Wii build bit-identical** | After every change to the decompiled code, the Wii `main.dol` must still have SHA-1 `9a71008ae1ee9010e267fa67d1f0b0d4f0e895dd`, so no change can alter the Wii game. To repeat the check, build `src/`, `include/` and `libs/` with the tools of [Petari's repository](https://github.com/SMGCommunity/Petari). They are not included here. |
| **Every decomp change listed** | [`PENDING_DECOMP_CHANGES.md`](../platform/3ds/PENDING_DECOMP_CHANGES.md) records each 3DS-only change, with its reason. |
| **Real hardware only** | The builds are tested on a real New 2DS XL and on a real Old 3DS. An emulator never decides that something works. One GPU hang never appeared in one. |
| **Independent audits** | Private scripts compare every converted resource (materials, textures, models, particles, layouts) with the decomp's structures and Dolphin's GX rules, never with the port's own code. Each result is identical, minor difference, reduced on purpose, approximated, not supported or not checked. Nothing is rounded up. They are development tools, so they are not published. |

---

## 3. The Wii Build Stays Identical

**Rule.** The decompiled sources (`src/`, `include/`, `libs/`) change only inside
`#ifdef __3DS__`, with a comment above each block saying what the 3DS does there and why.
`#ifdef __OLD3DS__` marks the cuts made for the Old 3DS's speed. Both names are defined in every
3DS build. Everything the Wii compiler sees stays as Petari wrote it.

```cpp
// 3DS: what this block does, and why.
#ifdef __3DS__
    // the 3DS code
#else
    // Petari's original code, untouched
#endif
```

| Why | |
|---|---|
| The Wii build is the reference | If it still matches the disc byte for byte, the logic compiled for the 3DS is the real game's. |
| The port stays separable | Anyone can see what the port changed, and why. |
| Petari updates stay possible | New Petari code merges without untangling port edits. |

**Checked by** the SHA-1 above, and by a script that shows every touched file as the Wii
compiler sees it and must report zero differences.

## 4. 2 Worlds: Game and Host

| World | Contents | Compiled with |
|---|---|---|
| **Game** | Petari (`src/`), the Wii SDK replacements (`platform/3ds/rvl/`), the renderer (`platform/3ds/gx/`) | the Wii compiler's conventions: `-fno-short-enums -fshort-wchar -fexec-charset=CP932`, the decomp's own standard headers |
| **Host** | `platform/3ds/host/`: graphics, audio, files, threads, input, through libctru and Citro3D | normal 3DS homebrew settings |

The 2 worlds talk only through one C header, [`host.h`](../platform/3ds/host/host.h).

**Why.** The game expects the Wii compiler's enum sizes, a 2-byte `wchar_t`, Shift-JIS strings
and its own C headers. The 3DS libraries expect others. Mixed in one file, structure sizes
would silently disagree. A thin C boundary makes every crossing explicit. The build
configuration, [`configure.py`](../tools/3ds/configure.py), keeps the 2 sets of flags apart.

## 5. Graphics Without GX

| | Wii (GX) | 3DS (PICA200) |
|---|---|---|
| Colour stages | 16 TEV stages | 6 combiners |
| Indirect textures | yes | no |
| Clipping | all sides | near plane only |
| Depth as a texture | yes | no |

**Rule.** No Wii GPU command is interpreted while the game runs. Everything is drawn straight
on the PICA through Citro3D:

| What | How |
|---|---|
| **Models** | Materials and vertices are compiled on the PC (`tools/3ds/native/mat.py`, `n3d.py`) into PICA-ready `.n3d` files. [`native.cpp`](../platform/3ds/gx/native.cpp) loads them. [`native_submit.cpp`](../platform/3ds/gx/native_submit.cpp) draws them with the game's matrices and animated values. On a New 3DS the models a scene has not drawn yet are read in the background ([`fs.c`](../platform/3ds/host/fs.c), "Reading early"), so the first draw does not wait for the SD card. |
| **Hand-written draws** (effects, HUD, water...) | `TDDraw` (`DirectDraw.*`). The game's draw code has 3DS branches that set Citro3D state, through one GX-to-PICA table ([`GXToCitro3D.hpp`](../platform/3ds/include/GXToCitro3D.hpp)). |
| **Particles** (JPA) | batched by [`particle.cpp`](../platform/3ds/gx/particle.cpp) |
| **2D layouts** (nw4r) | colour stages compiled by [`tev_compile.cpp`](../platform/3ds/gx/tev_compile.cpp) |

**Why not emulate GX?** An early version did, interpreting GX commands on the CPU every frame,
and it was far too slow. Work that never changes (materials, vertex and texture formats) is
better done once on the PC than 30 times a second on the console.

> [!NOTE]
> **The cost.** A draw that was not moved to Citro3D is invisible, so a missing object
> is a bug to fix on its own. Effects the PICA cannot express are approximated, and
> [`HARDWARE_LIMITS.md`](../platform/3ds/HARDWARE_LIMITS.md) lists them.

**PICA traps the code works around.** Each one is commented where it is handled.

| Trap | Workaround |
|---|---|
| Clipping on the near plane only | Huge triangles that cross the camera plane are clipped on the CPU ([`native_clip.cpp`](../platform/3ds/gx/native_clip.cpp), [`clip.c`](../platform/3ds/host/clip.c)). |
| Projected textures warp on large triangles | Those triangles are subdivided on the CPU first (`native_clip.cpp`). |
| The real GPU hangs unless a vertex shader writes every output component, on every path | All shaders in `platform/3ds/host/shaders/` do. Emulators do not show this hang. |

## 6. Game Files

**Rule.** A PC converter, [`convert_smg_files.py`](../tools/3ds/convert_smg_files.py), turns
the disc's files into 3DS-ready files on the SD card, once. The console never converts anything
heavy.

| Converted | Into |
|---|---|
| Byte order | little-endian (the Wii is big-endian) |
| Textures | PICA formats, smaller where memory demands it |
| Models | `.n3d` (section 5) |
| Sounds and music | The 3DS sound formats (NW4C): one sound archive, `Galaxy.bcsar`, with the sequences, banks and waves, and the streamed music as `.bcstm` in DSP-ADPCM ([`nw4c_audio.py`](../tools/3ds/nw4c_audio.py), with [pysar-core](https://github.com/Ogu-99/pysar_backend)) |
| Movies | H.264, for the New 3DS's hardware decoder. Left out for an Old 3DS, which has none |

**Why.** The 3DS CPU is far slower than a PC, writing to the SD card during the game runs at
about 45 KB/s, and converting once keeps loading times and memory down.

**Updates.** The converted files carry a version number (`FILES_VERSION` in the converter), and
the models' format has its own. When a release changes one, only the affected files are
converted again. The disc's music streams
(`AudioRes/Stream`) and wave archives (`AudioRes/Waves`) stay on the SD card beside the NW4C
sounds, since the game's sound code still opens them.

The converter is one self-contained file. The format modules of
[`tools/3ds/builder/`](../tools/3ds/builder/) and [`tools/3ds/native/`](../tools/3ds/native/)
are packed inside it by [`bundle_converter.py`](../tools/3ds/bundle_converter.py), which must
be run after changing them. Run on its own, the converter opens a small window. The builder
runs it without one.

## 7. The Wii SDK, Replaced

[`platform/3ds/rvl/`](../platform/3ds/rvl/) replaces what the game calls in the Wii SDK:

| Area | Replacement |
|---|---|
| Threads, interrupts, timers (OS) | 3DS threads, with interrupts delivered at safe points |
| Disc reads (DVD) | files on the SD card |
| Saves (NAND) | files on the SD card (`sdmc:/smg/nand`). A new save takes the old one's place only when all of it is on the card |
| Wii Remote and Nunchuk (KPAD) | buttons, Circle Pad, touch screen |
| Audio DSP | The game's sound code (JAudio2) still decides what plays, when and how loud. The notes themselves are played by an NW4C sound engine ([`host/nw4c/`](../platform/3ds/host/nw4c/)) on the 3DS's audio chip, with 15 voices, and up to 22 while the music leaves some channels free. The Wii has 64. The chip cannot make the echo, so on a New 3DS it is mixed in software ([`dsp.cpp`](../platform/3ds/rvl/dsp.cpp)). The engine and the echo run on a second core (table below). If that core stops answering, core 0 takes over. The streamed music plays on the chip from the `.bcstm` files ([`stream.c`](../platform/3ds/host/stream.c)). Releases up to 0.24.1 mixed all of JAudio2's channels in software instead. |
| Audio output | The Wii mixes for a TV. On the 3DS's small speakers the voices and the music play at twice the level. The echo and the movies' sound, which only a New 3DS has, also go through a high-pass filter, since the speakers play no bass, and a limiter. With headphones everything plays as mixed ([`audio.c`](../platform/3ds/host/audio.c), [`voice.c`](../platform/3ds/host/voice.c)). |
| Mii (RFL) | heads built from the console's own Mii data |

**Performance.** The game's logic runs 60 steps a second, as on the Wii. The Wii also draws 60
frames a second. The port draws at most 30, 1 every 2 steps. The work is shared by 2 cores:

| Work | New 3DS | Old 3DS |
|---|---|---|
| The game's logic, and the recording of each draw | core 0 | core 0 |
| The render worker, which works out the recorded draws and sends them to the GPU ([`gfx.c`](../platform/3ds/host/gfx.c)), and the sound engine | core 2 | core 1, which belongs to the system and lends the game 30% of its time |

When the game falls behind, it catches up: the logic runs again without drawing, so the game
speed is kept and fewer frames are drawn. It then draws 1 step in 3, and 1 in 4 when it is far
behind. The game's code is compiled at `-O2` ([`configure.py`](../tools/3ds/configure.py)). An
Old 3DS has little cache, and `-O2` makes the code 14 to 29% smaller than `-O3`.

## 8. The Builder and Its Updates

The builder turns the user's disc image into the CIA and the SD card's files. What it does step
by step is in [BUILDER.md](BUILDER.md). It is one program per system, made of 2 parts:

| Part | Source | Updated by |
|---|---|---|
| **Launcher**: Python itself, Qt (PySide6, for the windows), pysar-core (for the sounds), the helper programs (nodtool, bannertool, makerom), the update check and its small window | [`launcher.py`](../tools/beta/launcher.py), packed by [`build_builder.py`](../tools/beta/build_builder.py) | downloading a new program |
| **Builder**: the build steps, its window, the converter, the CIA metadata, the port's program (`smg.elf`) | [`galaxyctr_builder.py`](../tools/beta/galaxyctr_builder.py), [`builder_window.py`](../tools/beta/builder_window.py) and the files they use | itself, at every start |

**How it updates.** The launcher keeps the folder `GalaxyCTR-Builder-files` in the user's
settings folder, with the source code and the `smg.elf` of the release in use. At every start it
asks GitHub for the latest release. If that is not the one in the folder, it downloads it into
`GalaxyCTR-Builder-files/download`, checks it (a whole archive, the builder inside it, an ELF
program) and only then swaps it in with 2 renames. A failed download leaves the old copy as
it was. It then imports the builder from the folder and hands it the helper programs and the
port's program through the environment (`GALAXYCTR_TOOLS`, `GALAXYCTR_ELF`). Without internet,
it runs the newest copy it has, the folder's or the one inside the program.

**Why.** A release with fixes then reaches every user the next time they run the builder they
already have. Only a change to the launcher or the helper programs needs a new program. In that
case the builder declares a higher `LAUNCHER_NEEDED`, and an older launcher tells the user to
download the new one instead of running it.

**The window.** Launchers from version 2 on carry Qt. The builder shows its window only when Qt is
there and works ([`builder_gui.py`](../tools/beta/builder_gui.py)). On Linux another copy of the
program opens a test window first, because Qt ends the whole program when the system lacks a
library it needs. Otherwise the builder runs in a terminal, with the same steps and questions.
Older launchers, which have no Qt, still download each new release and run it. The builder
then sees that there is no window and replaces the program itself
(`replace_program` in `galaxyctr_builder.py`): it downloads the release's program for the
system, renames the running one to `<name>.replaced` (Windows lets a running program be renamed,
not deleted), puts the new one under the old name and starts it. The new launcher waits for the
old program to end and deletes the `.replaced` file (`finish_replacement` in `launcher.py`). If
anything fails, the old program is put back and the build runs in its terminal.
The build runs in a thread of its own. Its lines, steps and progress reach the window as Qt
signals, and each question waits for the dialog's answer.

**How a release is made.**

1. The developer builds the public beta's program (`python tools/beta/build_builder.py --elf-only`)
   and tests it on real consoles.
2. A GitHub release is created with that `smg.elf`.
3. The [`builder.yml`](../.github/workflows/builder.yml) workflow, run by hand with the
   release's tag, packs the program for Windows, Linux and macOS and attaches them to the
   release.

## 9. Reading the Code

1. **Section boxes.** Every block of port code opens with a box that sums up, in plain English,
   what it does and why:

   ```cpp
   // ##############################################################################
   // # Subdivision of projected textures                                          #
   // #                                                                            #
   // # The PICA interpolates texture coordinates per triangle, so large triangles #
   // # are cut on the CPU first ...                                               #
   // ##############################################################################
   ```

   Python files use `#`, the shader `;`, C and C++ `//`.
2. **Comments explain intent** wherever a line's purpose is not obvious.
3. **Cross-references** name the related file and section, so you know where to look next.
4. **Commit messages** say what changed and why, in full sentences.

## 10. Repository Map

What each folder holds is in [BUILDING.md](BUILDING.md#the-repository).

## 11. New 3DS and Old 3DS

The builder asks which console the game is for. The program (`smg.elf`) is the same for both, and
so are the converted files, but for the movies. What changes is how the program is packed
(`CONSOLES` in [`galaxyctr_builder.py`](../tools/beta/galaxyctr_builder.py)). At startup the
program sees how much memory it was given (`hostLowMemory` in
[`host.h`](../platform/3ds/host/host.h)) and chooses what to draw. The Old 3DS build is
experimental.

| | New 3DS | Old 3DS |
|---|---|---|
| Consoles | New 3DS, New 3DS XL, New 2DS XL | 3DS, 3DS XL, 2DS |
| CIA files | 1: `GalaxyCTR-New3DS.cia` | 2: `GalaxyCTR-Old3DS-1-game.cia` and `GalaxyCTR-Old3DS-2-start.cia` |
| Memory | 124 MB | 96 MB, the most an Old 3DS gives a game |
| CPU | 804 MHz with the L2 cache | 268 MHz |
| Movies | converted and played | left out, there is no video decoder for them |
| Turned off | nothing | see [Temporarily Off on the Old 3DS](#temporarily-off-on-the-old-3ds) |
| Reduced | see [Reduced on Both Consoles](#reduced-on-both-consoles) | the same |

**Why 2 files on an Old 3DS.** The HOME Menu crashes when a game asks for the 96 MB mode. So the
second file, *Super Mario Galaxy*, starts in the normal mode and restarts the console into the
first one. The first one is the game itself, and its icon is called *DO NOT DELETE OR OPEN*. For the
same reason the HOME button does not open the HOME Menu during the game. It closes the game, and
the console restarts in the normal mode (`hostMainLoop` in `platform/3ds/host/main.c`).

**Speed on an Old 3DS.** The game runs below full speed. At the Comet Observatory it ran at about
79% of its speed, with about 14 frames a second (test version 0.25.70).

> [!WARNING]
> A CIA installer cannot refuse a console model, so the game checks it at startup. The New 3DS's
> file on an Old 3DS says what to install, and closes (`platform/3ds/host/main.c`).

### Temporarily Off on the Old 3DS

The program is the same for both consoles, and these are temporary choices for speed and memory,
to be turned on again when there is room. The movies are the exception: the Old 3DS has no video
decoder.

| What | What you see | Why |
|---|---|---|
| Movies | They are skipped, and the game goes on after them. | There is no video decoder. |
| Bloom | No soft glow around bright objects. | Its copies and blurs of the screen take too long. |
| Shadows of objects, enemies and characters | None on the ground or on water. Mario keeps his own. | Speed. Each shadow is drawn twice. |
| Shape of Mario's shadow | It changes once every 3 frames, so it follows his moves in small steps. | Speed. Mario is drawn 1 more time for it. |
| Mario's reflection on glass and ice floors | His normal shadow is there instead. His reflection in water stays. | Speed. Mario is drawn 3 more times for it. |
| Particles in the 3D scene | Most dust, sparkles, smoke and splashes are missing. The effects of the 2D screens, the glowing ones and the ones that bend the picture stay. | Speed. They still run unseen, because the game waits for some of them to end. |
| Distortion layer of 4 planets (`PeachCastleGardenPlanet`, `ForestHomePlanet`, `ReverseKingdomPlanet`, `ElectricBazookaPlanet`) | The planet is drawn without this extra layer. | Speed. The layer is a second model over the planet. |
| Echo of the sound | No echo in caves and large rooms. Music and sounds play. | Speed. The sound chip cannot make it, so the CPU would. |
| Beat of the frames | Always 1 frame every 2, 3 or 4 steps of the game. It goes down to 1 in 3 and 1 in 4 at other limits than on a New 3DS. | A frame takes longer to draw, and an uneven beat makes the motion jerk. |

### Reduced on Both Consoles

These save time or memory. Distances are in the game's metres (100 units). What changes because
the GPU works differently is in [HARDWARE_LIMITS.md](../platform/3ds/HARDWARE_LIMITS.md).

| What | What you see |
|---|---|
| Frames a second | At most 30, and 60 on the Wii. When the game is behind, 20, then 15. The logic keeps its 60 steps a second (section 7). |
| Shadows of far objects | Only objects within 40 m of the camera have one. The Old 3DS draws none. |
| Fur | Only within 40 m of the camera. Bodies farther away are smooth. |
| Groups of flowers and grass | Drawn up to 50 m away, and up to 100 m on the Wii. |
| Particles | Steady effects have half as many, and down to a fifth while the game is behind. Effects of 1 second or less, ribbons, and effects that release particles only every few steps, are whole. |
| Flags | Loose flags stop waving after 2 seconds. Flags fixed to something that moves go on. |
| Small far objects | Under 16 pixels of radius they are 1 simple shape, with colours taken from their textures ([`far.py`](../tools/3ds/native/far.py)). Objects whose shape is changed by code are drawn whole. |
| Far planets | A simplified version fades in over the full one, from at most 85 m away and nearer for large planets. |
| Large buildings of the Comet Observatory | The same fade, between 28 and 37 m for the domes and between 14 and 20 m for the others. |
| Small decorations of the Comet Observatory | Star plates, dome entrances, ornaments and the countdown plate are not drawn while they are small on screen. |
| Ribbons of the Launch Stars' paths | Their bends are less round while the game is behind. |
| Miniature galaxies in the domes | They can appear a few frames late. |
| Mario's outline behind walls | It shows only when the level itself hides him, not when a character does. |
| Size of the textures | At most 128 pixels a side for models and 256 for skies. The effects' textures decoded on the console have 64. Menus and texts keep theirs. |
| Format of the textures | Compressed for the 3DS (ETC1), with slightly less exact colours. Most have no mipmaps, the smaller copies for far surfaces. |
| Movies, on a New 3DS | 400x194 at 30 frames a second, from 640x368 at 60. |

## 12. Known Compromises

- What is off on the Old 3DS, and what is reduced on both consoles, is in
  [section 11](#11-new-3ds-and-old-3ds).
- Water, heat haze, distortions, depth of field and screen blur are approximated, because the
  GPU works differently. [HARDWARE_LIMITS.md](../platform/3ds/HARDWARE_LIMITS.md) says how.
- The few textures that change with distance on purpose (Beach Bowl's sea, some water, skies and
  metal grids) keep their own mipmaps, as on Wii (`MIPMAPPED` in
  `tools/3ds/builder/texreduce.py`).
- On a New 3DS the busiest areas, such as the Comet Observatory and Honeyhive Galaxy, still run
  below full speed.
