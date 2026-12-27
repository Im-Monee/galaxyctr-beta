# Building From Source

## The Port's Program

Install [devkitPro](https://devkitpro.org/) (3DS toolchain, libctru, citro3d),
[ninja](https://ninja-build.org/) and Python 3, then run from the repository's root:

```sh
python tools/3ds/configure.py
ninja -f build/3ds/build.ninja
```

`configure.py` looks for devkitPro in `C:/devkitPro` on Windows and in `/opt/devkitpro` on Linux
and macOS. The variables `DEVKITPRO_WIN` (Windows) and `DEVKITPRO` (Linux and macOS) change that.
So does `--devkitpro <folder>`. The result is `build/3ds/smg.elf`.

The same `smg.elf` runs on the New 3DS and the Old 3DS. Only the CIA made from it changes
([details](DETAILS.md#11-new-3ds-and-old-3ds)). A release's program is built with the public beta's
options: `python tools/beta/build_builder.py --elf-only`.

The game files are not part of the build. The builder converts them from the user's disc
([BUILDER.md](BUILDER.md)).

## The Repository

| Path | Holds |
|---|---|
| [`src/`](../src/), [`include/`](../include/), [`libs/`](../libs/) | Petari's decompiled game. Every change the port makes to it is under `#ifdef __3DS__`, so the Wii build stays byte-identical, and is listed in [PENDING_DECOMP_CHANGES.md](../platform/3ds/PENDING_DECOMP_CHANGES.md). |
| [`platform/3ds/host/`](../platform/3ds/host/) | the host world: startup and the console check (`main.c`), graphics state (`gfx.c`), CPU clipping (`clip.c`), audio, movies, files, threads, the diagnostics log (`debug.c`) |
| [`platform/3ds/gx/`](../platform/3ds/gx/) | the native renderer: models, draw submission, clipping, particles, layouts |
| [`platform/3ds/rvl/`](../platform/3ds/rvl/) | the Wii SDK replacements |
| [`platform/3ds/host/nw4c/`](../platform/3ds/host/nw4c/) | the NW4C sound engine: the sound archive, banks, waves and sequences, with no 3DS calls |
| [`platform/3ds/snd/`](../platform/3ds/snd/) | the game's sound code (JAudio2) joined to the NW4C engine, in place of some of its files |
| [`platform/3ds/include/`](../platform/3ds/include/) | headers shared by the game and the renderer |
| [`tools/3ds/configure.py`](../tools/3ds/configure.py) | the build configuration (writes `build/3ds/build.ninja`) |
| [`tools/3ds/convert_smg_files.py`](../tools/3ds/convert_smg_files.py) | the PC converter of the game files |
| [`tools/3ds/nw4c_audio.py`](../tools/3ds/nw4c_audio.py) | the converter of the game's sounds into the NW4C formats, with pysar-core |
| [`tools/3ds/builder/`](../tools/3ds/builder/), [`tools/3ds/native/`](../tools/3ds/native/) | the converter's format modules and the material compiler |
| [`tools/3ds/cia_showcase.rsf`](../tools/3ds/cia_showcase.rsf) | the CIA's description for the New 3DS. The builder changes it for the Old 3DS. |
| [`tools/beta/`](../tools/beta/) | the builder, its launcher and its packer |
| [`docs/`](README.md) | this documentation |
| [`branding/`](../branding/) | the project's logo |
| [`licenses/`](../licenses/README.md) | the licenses of the programs the builder carries |

Why the code is split this way is in [DETAILS.md](DETAILS.md).
