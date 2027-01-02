<p align="center">
  <img src="branding/title.png" alt="GalaxyCTR" width="640">
</p>

<p align="center"><i>A native port of Super Mario Galaxy for Nintendo 3DS.</i></p>

<p align="center">
  <a href="https://discord.gg/Fftp79uaJ7"><img src="https://img.shields.io/badge/Discord-Join%20the%20server-5865F2?style=for-the-badge&logo=discord&logoColor=white" alt="Join the Discord"></a>
</p>

---

GalaxyCTR runs *Super Mario Galaxy* (USA) on the New 3DS and the Old 3DS. It is built on the
[Petari](https://github.com/SMGCommunity/Petari) decompilation, so the game's own code runs on
the 3DS. It is not an emulator.

GalaxyCTR 0.27.0 is the latest update of the **Second Open Beta**. Its graphics were compared with
the Wii game all over the game, and its texts explain the 3DS's buttons.
[Watch the teaser](https://youtu.be/l5W9vrucHKE).

> [!NOTE]
> **No game data is included.** You need your own copy of the game. The builder makes
> everything from it, on your computer.

> [!IMPORTANT]
> This is **not** a project of SMGCommunity, and it is not endorsed by them. The port's code is
> written with AI assistance ([details](docs/DETAILS.md#2-ai-use)).

## New 3DS and Old 3DS

The whole game is there on both. The builder asks at every build which console it is for.

| | New 3DS | Old 3DS |
|---|---|---|
| **Consoles** | New 3DS, New 3DS XL, New 2DS XL | Old 3DS, Old 3DS XL, 2DS |
| **Status** | public beta | **experimental build** |
| **CIA files to install** | 1: `GalaxyCTR-New3DS.cia` | 2: `GalaxyCTR-Old3DS-1-game.cia` and `GalaxyCTR-Old3DS-2-start.cia` |
| **Movies** | yes | no, the game goes on without them |
| **Speed** | at most 30 frames a second. The busiest places run below full speed. | below full speed. The Comet Observatory, one of the busiest places, ran at about 14 frames a second in the last test. |

Some effects are off for now on the Old 3DS
([list](docs/DETAILS.md#temporarily-off-on-the-old-3ds)), and some are reduced on both consoles
([list](docs/DETAILS.md#reduced-on-both-consoles)).

## What You Need

| | |
|---|---|
| **Console** | one of the consoles above, with [Luma3DS](https://github.com/LumaTeam/Luma3DS) and a CIA installer such as FBI |
| **Game** | your own disc image of *Super Mario Galaxy*, USA release (`RMGE01`): ISO, WBFS, RVZ or another common format |
| **Computer** | Windows, Linux or macOS, with about 9 GB free and OpenGL 2.1 or newer |
| **SD card** | about 2 GB free |
| **Sound** | the file `sdmc:/3ds/dspfirm.cdc`. Run the homebrew app DSP1 once to create it. |

## How to Install

1. Download the builder for your system from [Releases](../../releases/latest).
2. Put it in a folder of its own and run it.
   - **Windows:** if SmartScreen stops it, choose *More info*, then *Run anyway*.
   - **macOS:** download the `.zip` (`arm64` for Apple silicon, `x86_64` for Intel), unzip it and open *GalaxyCTR Builder*. The first time, macOS stops it: open *System Settings*, then *Privacy & Security*, and choose *Open Anyway*.
   - **Linux:** run `chmod +x GalaxyCTR-Builder-linux-x86_64` first.
3. The first time, a small window asks for your disc image and reads it once. Then the builder's
   window opens. Choose *Start the build*, then your console: *New 3DS* or *Old 3DS*. The
   conversion takes a while.
4. Copy the files to your 3DS: over Wi-Fi with an FTP app on the 3DS (several files at once, 5 by
   default), or to the SD card in your computer. You can also copy them later, with the steps
   saved in `install_guide.txt`.
5. Install the game with FBI.
   - **New 3DS:** `cias/GalaxyCTR-New3DS.cia`.
   - **Old 3DS:** both `cias/GalaxyCTR-Old3DS-1-game.cia` and `cias/GalaxyCTR-Old3DS-2-start.cia`. Then open *Super Mario Galaxy* in the HOME Menu. The 3DS restarts into the game. Leave the other icon, *DO NOT DELETE OR OPEN*, where it is.

Your saves are kept every time you run the builder. To bring your Wii save, use *Convert a Wii
save* in the builder's *Settings* ([details](docs/BUILDER.md#bringing-your-wii-save)).

## How to Update

Run the builder again, choose your console, then install the new CIA files. The builder downloads
the newest release by itself before it starts. The 0.25.0 and 0.26.0 builders update themselves to 0.27.0. If
yours is older and asks for a new program, download it from [Releases](../../releases/latest).

If you chose to keep the game files, an update does not need the disc image and is much faster
([details](docs/BUILDER.md#your-settings)). The first update to 0.27.0 converts many files again.

## Help and Bug Reports

Ask in the [Discord server](https://discord.gg/Fftp79uaJ7). To report a bug, read
[CONTRIBUTING.md](docs/CONTRIBUTING.md) first. It says which files to send and where to find them.

## Help Develop GalaxyCTR

The development team is open to new contributors. You do not need to be a programmer: testing,
research, graphics investigation, tools and documentation all help. AI tools are welcome, as long
as you test your work on real hardware.

1. Read the [Development Roadmap](docs/ROADMAP.md) for the current priorities.
2. Read the [documentation](docs/README.md), in particular [DETAILS.md](docs/DETAILS.md).
3. Apply in the [Discord server](https://discord.gg/Fftp79uaJ7)'s `#development-applications`
   channel, following its guidelines post.

## Documentation

Everything else is in [docs/](docs/README.md): what the builder does step by step, how to build
the port from source, and the design of the port.

## Credits and License

The port stands on the work of [SMGCommunity / Petari](https://github.com/SMGCommunity/Petari),
devkitPro and many others, listed in [docs/CREDITS.md](docs/CREDITS.md). The port's own code is
under the [MIT License](LICENSE). Petari's code keeps its CC0 license
([LICENSE-Petari](LICENSE-Petari)). The builder executables carry
[pysar-core](https://github.com/Ogu-99/pysar_backend), which is GPL-3.0, so they are distributed
under the GPL-3.0 ([licenses/](licenses/README.md)).

Super Mario Galaxy is a trademark of Nintendo. This project is not affiliated with Nintendo.
