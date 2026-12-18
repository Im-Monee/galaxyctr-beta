# Third-party licenses

The builder executables carry these programs and libraries, unchanged.
Their license texts are in this folder and inside every builder executable.

| Component | Project | Version | License | Files |
|---|---|---|---|---|
| nodtool | [encounter/nod-rs](https://github.com/encounter/nod-rs) | v2.0.0-alpha.12 | MIT or Apache-2.0, at your choice | `nodtool-LICENSE-MIT.txt`, `nodtool-LICENSE-APACHE.txt` |
| makerom | [3DSGuy/Project_CTR](https://github.com/3DSGuy/Project_CTR) | makerom-v0.19.0 | MIT | `makerom-LICENSE.txt` |
| bannertool | [diasurgical/bannertool](https://github.com/diasurgical/bannertool) | 1.2.0 (built from its source on macOS) | MIT | `bannertool-LICENSE.txt` |
| Python | [python.org](https://www.python.org/) | 3.12 | PSF License | `python-LICENSE.txt` |
| certifi | [certifi/python-certifi](https://github.com/certifi/python-certifi) | 2026.7.22 | MPL-2.0 | `certifi-LICENSE.txt` |
| Qt for Python (PySide6-Essentials, PySide6-Addons, shiboken6) and the Qt libraries it carries | [qt.io/qt-for-python](https://www.qt.io/qt-for-python) | 6.11.2 | LGPL-3.0, used under it (the LGPL adds to the GPL-3.0, so both texts are here) | `qt-pyside6-LICENSE-LGPL-3.0.txt`, `qt-pyside6-LICENSE-GPL-3.0.txt` |
| pysar-core, the library behind Pysar 2, by Ogu99 (converts the game's audio to the 3DS formats) | [Ogu-99/pysar_backend](https://github.com/Ogu-99/pysar_backend) | 0.1.0b1 | GPL-3.0-only | `pysar-core-LICENSE-GPL-3.0.txt` |
| Opus, inside pysar-core | [xiph/opus](https://opus-codec.org/) | as carried by pysar-core 0.1.0b1 | BSD-3-Clause | `pysar-core-opus-COPYING.txt` |
| FAAD2, inside pysar-core | [knik0/faad2](https://github.com/knik0/faad2) | as carried by pysar-core 0.1.0b1 | GPL-2.0-or-later | `pysar-core-faad2-COPYING.txt` |
| dr_libs (dr_flac), inside pysar-core | [mackron/dr_libs](https://github.com/mackron/dr_libs) | as carried by pysar-core 0.1.0b1 | Unlicense or MIT-0, at your choice | `pysar-core-dr_libs-LICENSE.txt` |
| stb_vorbis, inside pysar-core | [nothings/stb](https://github.com/nothings/stb) | as carried by pysar-core 0.1.0b1 | MIT or Unlicense, at your choice | `pysar-core-stb_vorbis-LICENSE.txt` |
| FFmpeg (libavcodec, libavformat, libavutil, libswresample, libswscale), inside Qt Multimedia (the window's music) | [ffmpeg.org](https://ffmpeg.org/) | 7.1.1, as carried by PySide6-Addons 6.11.2 | LGPL-2.1-or-later | `ffmpeg-LICENSE-LGPL-2.1.txt` |
| Mesa llvmpipe (`opengl32sw.dll`, Windows only), inside Qt: OpenGL drawn by the CPU when the computer has no OpenGL driver | [mesa3d.org](https://www.mesa3d.org/), with [LLVM](https://llvm.org/) | as carried by PySide6-Essentials 6.11.2 | MIT, LLVM: Apache-2.0 with LLVM Exceptions | `mesa-LICENSE.txt`, `mesa-llvm-LICENSE.txt` |
| zstandard (python-zstandard), used by pysar-core | [indygreg/python-zstandard](https://github.com/indygreg/python-zstandard) | 0.26.0 | BSD-3-Clause | `zstandard-LICENSE.txt` |

The executables are packed with [PyInstaller](https://pyinstaller.org/). Its bootloader is
GPL-2.0 with an exception that allows packed programs under any license.

## The builder executables are GPL-3.0

pysar-core is GPL-3.0-only, so a builder executable, which carries it, is distributed under the
GPL-3.0 as a whole (`pysar-core-LICENSE-GPL-3.0.txt`). The complete source of each release is
this repository at that release's tag. Pack it yourself as
[BUILDER.md](../docs/BUILDER.md#packing-the-builder-yourself) explains. The files of this
repository keep their own licenses: the GPL-3.0 applies to the executables that combine them
with pysar-core.

pysar-core and the libraries inside it are not changed. Their source code is at
[Ogu-99/pysar_backend](https://github.com/Ogu-99/pysar_backend) and on
[PyPI](https://pypi.org/project/pysar-core/0.1.0b1/).

Qt and PySide6 are not changed. Their source code is at
[code.qt.io](https://code.qt.io/cgit/pyside/pyside-setup.git/). FFmpeg is not changed either. Its
source code is at [ffmpeg.org](https://ffmpeg.org/download.html), tag `n7.1.1`. To use other Qt
libraries, pack the builder again with them, as
[BUILDER.md](../docs/BUILDER.md#packing-the-builder-yourself) explains: everything else needed is
in this repository.

The versions are the ones `.github/workflows/builder.yml` downloads and installs.
