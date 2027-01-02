"""Packs the GalaxyCTR builder into one executable for the system it runs on (PyInstaller).

Usage: python tools/beta/build_builder.py --tools <folder> [--elf <program>] [--release-tag <tag>]

<folder> holds this system's helper programs: nodtool, bannertool, makerom (with .exe
on Windows). Without --elf, the public beta's program is built first (build_release_elf).
--release-tag names the release the executable is built for (default "local"): the launcher
compares it with GitHub's latest release. The executable lands in build/beta/dist/. Run it
once per system (Windows, Linux, macOS): PyInstaller only builds for the system it runs on.
On macOS, --app packs "GalaxyCTR Builder.app" into build/beta/dist-app/<system>/ instead (pack_app).

What goes inside, and nothing else (no game data, see docs/DETAILS.md):
  launcher.py                  the program that starts: updates, then runs the builder
  source/                      the builtin copy of the source files the builder runs
                               (SOURCE_FILES, at their places in the repository)
  source.json                  the release that copy belongs to
  payload/smg.elf              the port's program, built without game data
  tools/<system>/              the helper programs
  Python's standard modules    every one the source files import, plus a margin (EXTRA_MODULES)
                               so that later releases, downloaded by the launcher, run too
"""

import argparse
import ast
import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "tools" / "beta"))
from launcher import system_key  # noqa: E402 - the same name the builder looks for

TOOLS = ("nodtool", "bannertool", "makerom")

# The files the builder runs (the launcher finds them in a whole source tree, so the builtin copy
# keeps their places): the builder, the one-file converter, the format modules the builder reads
# the save icon with, the CIA's metadata and the port's version.
SOURCE_FILES = (
    "tools/beta/galaxyctr_builder.py",
    "tools/beta/builder_gui.py",
    "tools/beta/builder_window.py",
    "tools/beta/builder_assets.py",
    "tools/beta/builder_sky.py",
    "tools/beta/builder_layout.py",
    "tools/beta/builder_game.py",
    "tools/beta/builder_sounds.py",
    "tools/beta/builder_firststart.py",
    "tools/beta/builder_font.py",
    "tools/beta/builder_music.py",
    "tools/beta/builder_particles.py",
    "tools/beta/builder_halo.py",
    "tools/beta/builder_loading.py",
    "tools/beta/builder_exeicon.py",
    "tools/beta/builder_save.py",
    "tools/beta/builder_banner.py",
    "tools/beta/builder_banner_planets.py",
    "tools/beta/builder_banner_sound.py",
    "branding/title.png",
    "branding/old3ds_game_icon.png",
    "branding/old3ds_game_banner.png",
    "branding/banner_galaxyctr.bin",
    "branding/banner_supermariogalaxy.bin",
    "tools/3ds/convert_smg_files.py",
    "tools/3ds/nw4c_audio.py",
    "tools/3ds/cia_showcase.rsf",
    "tools/3ds/builder/*.py",
    "tools/3ds/native/*.py",  # the model readers builder_assets.py uses for the window's sky
    "platform/3ds/host/build_version.h",
)


# ##############################################################################################
# # Python modules inside the executable                                                       #
# #                                                                                            #
# # PyInstaller only packs the modules the program it starts from imports. The source files    #
# # are packed as plain files (so a downloaded release can take their place), so their         #
# # standard-library imports are listed here by reading them, the converter's embedded        #
# # modules (tools/3ds/builder, tools/3ds/native) included. EXTRA_MODULES adds the ones a       #
# # later release is likely to start using; one it needs beyond these raises LAUNCHER_NEEDED   #
# # in galaxyctr_builder.py. Tkinter (the converter's own window) is left out: the builder     #
# # never opens it.                                                                            #
# ##############################################################################################
SCANNED = ("tools/beta/*.py", "tools/3ds/convert_smg_files.py", "tools/3ds/nw4c_audio.py", "tools/3ds/builder/*.py", "tools/3ds/native/*.py")
EXTRA_MODULES = (
    "argparse", "array", "base64", "bisect", "bz2", "collections", "concurrent.futures", "contextlib",
    "copy", "csv", "ctypes", "dataclasses", "datetime", "decimal", "difflib", "enum", "fnmatch",
    "fractions", "functools", "glob", "gzip", "hashlib", "heapq", "hmac", "html", "http.client",
    "io", "itertools", "json", "logging", "lzma", "math", "mmap", "multiprocessing", "operator",
    "pickle", "platform", "queue", "random", "re", "secrets", "selectors", "shlex", "shutil",
    "signal", "socket", "sqlite3", "ssl", "statistics", "string", "struct", "subprocess",
    "tarfile", "tempfile", "textwrap", "threading", "time", "traceback", "typing", "unicodedata",
    "urllib.error", "urllib.parse", "urllib.request", "uuid", "wave", "weakref", "xml.etree.ElementTree",
    "zipfile", "zlib",
)


def stdlib_imports():
    found = set(EXTRA_MODULES)
    for pattern in SCANNED:
        for path in REPO.glob(pattern):
            for node in ast.walk(ast.parse(path.read_text(encoding="utf-8"))):
                if isinstance(node, ast.Import):
                    found.update(alias.name for alias in node.names)
                elif isinstance(node, ast.ImportFrom) and node.module and node.level == 0:
                    found.add(node.module)
    return sorted(name for name in found
                  if name.split(".")[0] in sys.stdlib_module_names and name.split(".")[0] != "tkinter")


# ##############################################################################################
# # The public beta's program                                                                  #
# #                                                                                            #
# # The switches the developer's CIA script sets for the title-screen CIAs                     #
# # (platform/3ds/host/showcase.h), plus SMG_PUBLIC_BETA for the beta's bottom screen text     #
# # (main.c), but without the profile's timers: they slowed the game to 81-90% of its speed    #
# # for 100 loops in every 1200 (New 3DS, CIA 0.25.26). The header is put back as it was       #
# # afterwards, and the normal build rebuilt.                                                  #
# ##############################################################################################
BETA_SWITCHES = {"SMG_SHOWCASE": "1", "SMG_SHOWCASE_NATIVE": "1", "SMG_SHOWCASE_PROFILE": "0",
                 "SMG_PUBLIC_BETA": "1"}


def build_release_elf():
    import re

    header = REPO / "platform" / "3ds" / "host" / "showcase.h"
    original = header.read_bytes()
    text = original.decode("utf-8")
    for name, value in BETA_SWITCHES.items():
        text, count = re.subn(rf"#define {name} \d", f"#define {name} {value}", text)
        if count != 1:
            sys.exit(f"{name} not found in {header}")
    text = re.sub(r'#define SMG_START_STAGE ".*"', '#define SMG_START_STAGE ""', text)
    text = re.sub(r'#define SMG_START_DEMO ".*"', '#define SMG_START_DEMO ""', text)
    ninja = ["ninja", "-C", str(REPO), "-f", "build/3ds/build.ninja"]
    target = REPO / "build" / "beta" / "stage" / "payload" / "smg.elf"
    try:
        header.write_bytes(text.encode("utf-8"))
        subprocess.check_call([sys.executable, str(REPO / "tools" / "3ds" / "configure.py")])
        # The objects that read these switches, rebuilt even if a header dependency is missed.
        subprocess.check_call(ninja + ["-t", "clean"] + [f"build/3ds/obj/platform/3ds/host/{name}.o" for name in ("main", "debug", "gfx")])
        subprocess.check_call(ninja + ["build/3ds/smg.elf"])
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes((REPO / "build" / "3ds" / "smg.elf").read_bytes())
    finally:
        header.write_bytes(original)
        subprocess.check_call(ninja + ["-t", "clean"] + [f"build/3ds/obj/platform/3ds/host/{name}.o" for name in ("main", "debug", "gfx")])
        subprocess.check_call(ninja)
    return target


# ##############################################################################################
# # Packing                                                                                    #
# #                                                                                            #
# # Everything is staged in build/beta/stage first: the helper programs under their plain      #
# # names (find_tool in galaxyctr_builder.py asks for those), the source files at their        #
# # repository places, source.json. Then one PyInstaller run from launcher.py.                 #
# ##############################################################################################
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--elf", help="the port's program; by default the public beta's, built now")
    parser.add_argument("--tools", help="folder with this system's helper programs")
    parser.add_argument("--release-tag", default="local", help="the release this executable is built for")
    parser.add_argument("--app", action="store_true",
                        help="macOS: pack GalaxyCTR Builder.app instead of the one-file program (pack_app)")
    parser.add_argument("--elf-only", action="store_true",
                        help="only build the public beta's program, for a release (see .github/workflows/builder.yml)")
    args = parser.parse_args()
    if args.elf_only:
        print(build_release_elf())
        return 0
    if not args.tools:
        parser.error("--tools is needed")

    exe = ".exe" if os.name == "nt" else ""
    sep = os.pathsep  # PyInstaller's "source<sep>destination" for added files
    key = system_key()
    stage = REPO / "build" / "beta" / "stage"
    shutil.rmtree(stage / "tools", ignore_errors=True)
    shutil.rmtree(stage / "source", ignore_errors=True)
    added = []
    for tool in TOOLS:
        matches = sorted(Path(args.tools).glob(f"{tool}*{exe}"))
        if not matches:
            sys.exit(f"{tool}{exe} not found in {args.tools}")
        staged = stage / "tools" / key / f"{tool}{exe}"
        staged.parent.mkdir(parents=True, exist_ok=True)
        staged.write_bytes(matches[0].read_bytes())
        if exe == "":
            staged.chmod(0o755)
    added.append(f"{stage / 'tools'}{sep}tools")
    # The helper programs' license texts travel with them (licenses/README.md).
    added.append(f"{REPO / 'licenses'}{sep}licenses")

    for name in SOURCE_FILES:
        paths = sorted(REPO.glob(name))
        if not paths:
            sys.exit(f"{name} not found")
        for path in paths:
            target = stage / "source" / path.relative_to(REPO)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(path.read_bytes())
    (stage / "source.json").write_text(json.dumps({"tag": args.release_tag}), encoding="utf-8")
    added.append(f"{stage / 'source'}{sep}source")
    added.append(f"{stage / 'source.json'}{sep}.")
    elf = Path(args.elf).resolve() if args.elf else build_release_elf()
    added.append(f"{elf}{sep}payload")

    # The window (tools/beta/builder_window.py) needs Qt's core, drawing and widgets modules; the
    # source files are packed as plain files, so PyInstaller is told about them. On Windows the
    # program then starts without a terminal window (the builder opens one in terminal mode); on
    # Linux and macOS it stays a terminal program, which shows the window too.
    qt = []
    try:
        import PySide6  # noqa: F401 - only checked for
        qt = ["--hidden-import", "PySide6.QtCore", "--hidden-import", "PySide6.QtGui",
              "--hidden-import", "PySide6.QtWidgets", "--hidden-import", "PySide6.QtOpenGL",
              "--hidden-import", "PySide6.QtOpenGLWidgets",  # these two: the game's sky (builder_sky.py)
              "--hidden-import", "PySide6.QtMultimedia"]  # the game's music (builder_music.py)
    except ImportError:
        print("Note: PySide6 is not installed (pip install PySide6-Essentials): the builder will have no window.")
    if qt:
        # Qt Multimedia is in PySide6-Addons, not in PySide6-Essentials. Without it the builder has
        # no music, and the v0.24.0 builders, packed without it, stopped on their title screen.
        try:
            import PySide6.QtMultimedia  # noqa: F401 - only checked for
        except ImportError as error:
            sys.exit(f"PySide6.QtMultimedia does not load ({error}): pip install PySide6-Addons (the same version "
                     "as PySide6-Essentials), and on Linux the system libraries it names.")
    if args.app:
        return pack_app(added, qt, key)
    terminal = "--windowed" if os.name == "nt" and qt else "--console"
    spec = ["--onefile", terminal, "--name", f"GalaxyCTR-Builder-{key}",
            "--specpath", str(REPO / "build" / "beta")]
    build = ["--clean", "--noconfirm",
             "--distpath", str(REPO / "build" / "beta" / "dist"),
             "--workpath", str(REPO / "build" / "beta" / "pyinstaller")]
    return pyinstaller(spec, build, added, qt)


# ##############################################################################################
# # The macOS app                                                                              #
# #                                                                                            #
# # A program downloaded on its own loses its permission to run, and macOS opens it in TextEdit. #
# # So macOS users get "GalaxyCTR Builder.app" in a zip (the zip keeps the permission): opened   #
# # with a double click like any app, after one "Open Anyway" the first time (the app is not    #
# # signed by an Apple developer account). PyInstaller makes it as a folder program (--onedir), #
# # the form an app bundle takes. The workflow signs it ad hoc as a whole and zips it            #
# # (.github/workflows/builder.yml). The bare one-file program is still built and published: the #
# # first builders replace themselves with it (galaxyctr_builder.replace_program).              #
# ##############################################################################################
APP_NAME = "GalaxyCTR Builder"


def pack_app(added, qt, key):
    if sys.platform != "darwin":
        sys.exit("--app is for macOS only")
    if not qt:
        sys.exit("--app needs PySide6: an app without a window could not be used")
    spec = ["--onedir", "--windowed", "--name", APP_NAME,
            "--osx-bundle-identifier", "io.github.im-monee.galaxyctr-builder",
            "--specpath", str(REPO / "build" / "beta" / "app-spec")]
    build = ["--clean", "--noconfirm",
             "--distpath", str(REPO / "build" / "beta" / "dist-app" / key),
             "--workpath", str(REPO / "build" / "beta" / "pyinstaller-app")]
    return pyinstaller(spec, build, added, qt)


# ##############################################################################################
# # Linux: the C++ library comes from the user's system                                          #
# #                                                                                              #
# # PyInstaller packs the runner's libstdc++ and libgcc_s (Ubuntu 22.04). The user's graphics    #
# # driver is never packed: Mesa and its LLVM come from the user's system, and a newer Mesa      #
# # needs a newer libstdc++ (Ubuntu 24.04's LLVM 20 asks for GLIBCXX_3.4.32, the packed one has  #
# # 3.4.30). The older packed copy loads first, the driver does not load, and Qt stops with      #
# # "Could not initialize GLX" (GitHub issue 7, Linux Mint 22, Mesa 25.2.8). The system's own    #
# # copy is always at least as new: the program already needs the runner's glibc 2.35, and every #
# # system with that glibc has a libstdc++ of GCC 12 or later.                                   #
# ##############################################################################################
SYSTEM_LIBRARIES = ("libstdc++.so", "libgcc_s.so")


def pyinstaller(spec, build, added, qt):
    """Runs PyInstaller with the modules and files every builder program carries."""
    for module in stdlib_imports():
        spec += ["--hidden-import", module]
    spec += qt
    try:
        import certifi  # noqa: F401 - only checked for: the launcher's HTTPS certificates on macOS
        spec += ["--hidden-import", "certifi", "--collect-data", "certifi"]
    except ImportError:
        print("Note: certifi is not installed (pip install certifi); macOS builders need it for HTTPS.")
    # pysar-core converts the sounds (tools/3ds/nw4c_audio.py): the library whole, its compiled
    # parts and their companions, and zstandard, which it uses. Its playback (sounddevice and the
    # PortAudio library) is never used by the builder and stays out. licenses/README.md: GPL-3.0.
    try:
        import pysar_core  # noqa: F401 - only checked for
    except ImportError:
        sys.exit("pysar-core is not installed (pip install pysar-core==0.1.0b1): the builder converts the sounds with it.")
    spec += ["--collect-all", "pysar_core", "--collect-all", "zstandard", "--exclude-module", "sounddevice"]
    for item in added:
        spec += ["--add-data", item]
    script = str(REPO / "tools" / "beta" / "launcher.py")
    if not sys.platform.startswith("linux"):
        return subprocess.call([sys.executable, "-m", "PyInstaller", *spec, *build, script])
    # On Linux the spec file is written first and the system libraries are taken out of it.
    error = subprocess.call([sys.executable, "-m", "PyInstaller.utils.cliutils.makespec", *spec, script])
    if error:
        return error
    folder = Path(spec[spec.index("--specpath") + 1])
    spec_file = folder / f"{spec[spec.index('--name') + 1]}.spec"
    text = spec_file.read_text(encoding="utf-8")
    if "\npyz = PYZ(" not in text:
        sys.exit(f"{spec_file}: no 'pyz = PYZ(' line to put the library filter before")
    text = text.replace("\npyz = PYZ(", "\n# build_builder.py: the system's own C++ library (SYSTEM_LIBRARIES)\n"
                        f"a.binaries = [b for b in a.binaries if not os.path.basename(b[0]).startswith({SYSTEM_LIBRARIES!r})]"
                        "\npyz = PYZ(", 1)
    spec_file.write_text("import os\n" + text, encoding="utf-8")
    return subprocess.call([sys.executable, "-m", "PyInstaller", *build, str(spec_file)])


if __name__ == "__main__":
    sys.exit(main())
