# Credits

| Project | Used for |
|---|---|
| [SMGCommunity / Petari](https://github.com/SMGCommunity/Petari) | the decompilation this port is built on |
| [devkitPro](https://devkitpro.org/): libctru, citro3d | the 3DS toolchain and libraries |
| [3dbrew](https://www.3dbrew.org/) | 3DS hardware documentation |
| [Dolphin](https://dolphin-emu.org/) | the reference for Wii GPU behaviour used to check the port's graphics |
| [nod-rs](https://github.com/encounter/nod-rs) | reading the disc image |
| [Project_CTR](https://github.com/3DSGuy/Project_CTR) (makerom), [bannertool](https://github.com/diasurgical/bannertool) | building the CIA |
| [FFmpeg](https://ffmpeg.org/) | encoding the movies |
| [pysar-core](https://github.com/Ogu-99/pysar_backend) by Ogu99, the library behind [Pysar 2](https://github.com/Developers-Collective/Pysar) | converting the game's audio to the 3DS sound formats |

## Contributors

| Contributor | Work |
|---|---|
| [@stev-minecraf](https://github.com/stev-minecraf) | the 5:3 top screen ([#3](https://github.com/Im-Monee/galaxyctr-beta/pull/3)), the Mii fixes ([#4](https://github.com/Im-Monee/galaxyctr-beta/pull/4)), the sound mixing on core 2 ([#8](https://github.com/Im-Monee/galaxyctr-beta/pull/8)) |
| [@frilxy](https://github.com/frilxy) | the Linux build fixes ([#5](https://github.com/Im-Monee/galaxyctr-beta/pull/5)) |

Everyone who reported bugs is thanked in the [release notes](https://github.com/Im-Monee/galaxyctr-beta/releases).

## Licenses

The builder carries nodtool, makerom, bannertool, Python, certifi, Qt for Python (with FFmpeg
and, on Windows, Mesa) and pysar-core. Their licenses are in [licenses/](../licenses/README.md).
Because of pysar-core, the builder executables are distributed under the GPL-3.0.

Super Mario Galaxy is a trademark of Nintendo. This project is not affiliated with Nintendo.
