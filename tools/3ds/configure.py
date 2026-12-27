"""Generates build/3ds/build.ninja, which builds the Nintendo 3DS port as a .3dsx.

The sources are compiled in two separate worlds that must never share headers:

* Game world: the decompiled game, JSystem, nw4r and our reimplementation of the
  Wii SDK (platform/3ds/rvl). It sees the original Wii headers and is compiled to
  match the original compiler's ABI (int-sized enums, Shift-JIS string literals).
* Host world: platform/3ds/host, which talks to the 3DS through libctru and
  citro3d using the 3DS's own ABI (variable-sized enums).

The two worlds only communicate through platform/3ds/host/host.h, which uses plain
C types.

Usage: python tools/3ds/configure.py [--version RMGE01] [--devkitpro PATH]
(devkitPro's folder: on Windows $DEVKITPRO_WIN or C:/devkitPro, elsewhere $DEVKITPRO or
/opt/devkitpro.)
Then:  ninja -f build/3ds/build.ninja
"""

import argparse
import os
import subprocess
import sys
from pathlib import Path

# ##############################################################################################
# # What is built                                                                              #
# #                                                                                            #
# # The decompiled source trees and the parts of the Wii SDK that are compiled as they are;    #
# # everything else of the Wii SDK is replaced by platform/3ds/rvl. Only RMGE01 (USA) is       #
# # supported; the other versions exist because Petari's sources test VERSION.                 #
# ##############################################################################################
VERSIONS = ["RMGJ01", "RMGE01", "RMGP01", "RMGK01"]

# Decompiled source trees built into the port. The Wii SDK, MSL, the runtime,
# the debugger and the Mii library are replaced by the platform layer instead.
# No GX: the game draws through Citro3D (platform/3ds/gx: the native J3D renderer and the TEV
# translation), and neither the GX/GD SDK nor a GX command interpreter is linked (DETAILS.md, section 5).
GAME_SOURCE_DIRS = ["src/Game", "src/JSystem", "src/nw4r", "platform/3ds/rvl", "platform/3ds/gx", "platform/3ds/snd"]
# Decompiled files the port replaces with its own version (platform/3ds/snd: the NW4C audio).
REPLACED_SOURCES = {
    "src/JSystem/JAudio2/JASAramStream.cpp",
    "src/JSystem/JAudio2/JASChannel.cpp",
    "src/JSystem/JAudio2/JASTrack.cpp",
    "src/JSystem/JAudio2/JAUSeqCollection.cpp",
    "src/JSystem/JAudio2/JAUSeqDataBlockMgr.cpp",
    "src/Game/AudioLib/OverwriteJAudio.cpp",
}
HOST_SOURCE_DIRS = ["platform/3ds/host"]

# Parts of the decompiled Wii SDK that are portable as-is and reused directly.
SDK_SOURCES = ["src/RVL_SDK/os/OSMessage.c", "src/RVL_SDK/os/OSMutex.c",
    "src/RVL_SDK/mem/mem_allocator.c", "src/RVL_SDK/mem/mem_expHeap.c", "src/RVL_SDK/mem/mem_heapCommon.c", "src/RVL_SDK/mem/mem_list.c",
    # CPU-only Wii Remote speaker codecs retained for the game-side virtual audio path.
    "src/RVL_SDK/wenc/wenc.c", "src/RVL_SDK/thp/THPAudio.c",
    # The Wii's own "dummy ARAM" in MEM2, which this game uses instead of real ARAM.
    "src/RVL_SDK/aralt/aralt.c",
]

APP_TITLE = "Super Mario Galaxy"
APP_DESCRIPTION = "Unofficial 3DS port"
APP_AUTHOR = "Petari 3DS port"


# ##############################################################################################
# # Helpers                                                                                    #
# #                                                                                            #
# # Paths for the ninja file and for shell commands.                                           #
# ##############################################################################################
def ninja_escape(path):
    return str(path).replace("$", "$$").replace(" ", "$ ").replace(":", "$:")


def quote(path):
    return f'"{path}"'


# ##############################################################################################
# # Where devkitPro is                                                                         #
# #                                                                                            #
# # On Windows devkitPro's own DEVKITPRO variable holds an MSYS path (/opt/devkitpro) that a   #
# # Windows Python cannot open, so the Windows default is DEVKITPRO_WIN or C:/devkitPro. On    #
# # Linux and macOS it is DEVKITPRO or /opt/devkitpro, and the tools have no .exe suffix.      #
# ##############################################################################################
WINDOWS = sys.platform == "win32"
EXE = ".exe" if WINDOWS else ""


def default_devkitpro():
    if WINDOWS:
        return os.environ.get("DEVKITPRO_WIN", "C:/devkitPro")
    return os.environ.get("DEVKITPRO", "/opt/devkitpro")


# ##############################################################################################
# # Writing build/3ds/build.ninja                                                              #
# #                                                                                            #
# # The compiler flags of the two worlds, one rule per kind of step (compile, link, the .3dsx, #
# # the shaders), then a build line per source. Header dependencies come from the compiler     #
# # (ninja's deps = gcc), so ninja rebuilds what a changed header touches.                     #
# ##############################################################################################
def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", default="RMGE01", choices=VERSIONS)
    parser.add_argument("--devkitpro", default=default_devkitpro())
    args = parser.parse_args()

    root = Path(__file__).resolve().parents[2]
    os.chdir(root)

    dkp = Path(args.devkitpro)
    bin_dir = dkp / "devkitARM" / "bin"
    tools_dir = dkp / "tools" / "bin"
    version_num = VERSIONS.index(args.version)
    out = Path("build/3ds")

    # No game data is compiled in: the data files the Wii keeps inside main.dol are read from the
    # SD card at startup (platform/3ds/rvl/port_data.cpp), so the Wii build is not needed first.

    # ##############################################################################################
    # # Compiler flags                                                                             #
    # #                                                                                            #
    # # The game world sees the Wii's headers and MSL's environment (msl_compat.h,                 #
    # # force-included), with int-sized enums and 16-bit wchar_t like the Wii's compiler; the host #
    # # world sees libctru's. printf and friends are redirected to platform/3ds/rvl/printf.cpp     #
    # # with the linker's --wrap.                                                                  #
    # ##############################################################################################
    arch = "-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft"
    common = f"{arch} -O2 -g -fno-math-errno -mword-relocations -ffunction-sections -fdata-sections -fno-strict-aliasing -D__3DS__"
    # __OLD3DS__: the Old 3DS speed cuts (owner, 21 Dec 2026), each in #ifdef __OLD3DS__ or behind
    # OLD3DS_LIGHT_MODE() (host.h), and still asked at run time (hostLowMemory), so one build runs
    # on every model. Taking this define out builds the game without them.
    common += " -D__OLD3DS__"

    version_defs = " ".join([f"-D{v}={i}" for i, v in enumerate(VERSIONS)] + [f"-DVERSION={version_num}", "-DNDEBUG=1"])
    game_includes = " ".join(
        f"-I{p}"
        for p in [
            "platform/3ds/include",
            "include",
            "libs/JSystem/include",
            "libs/RVLFaceLib/include",
            "libs/RVL_SDK/include",
            "libs/Runtime/include",
            "libs/nw4r/include",
            "libs/MSL_C++/include",
            "platform/3ds/host",
        ]
    )
    # ##############################################################################################
    # # Game code at -O2                                                                           #
    # #                                                                                            #
    # # The same level as the host code (common's). From CIA 0.24.14 to 0.25.55 the game's code    #
    # # had -O3, chosen on a New 3DS, where the gain was within the noise. An Old 3DS keeps only   #
    # # 16 KB of code in its cache and has no second one: a loop of the game runs hundreds of      #
    # # objects' code once each, and most of the time goes to reading that code from memory. -O2   #
    # # is 14 to 29% smaller. Drawing a frame of real models at -O2 costs 8% less than at -O3,     #
    # # and -Os costs more than -O2 (tools/3ds/tests/models). Neither level changes a floating     #
    # # point result.                                                                              #
    # ##############################################################################################
    game_flags = (
        f"{common} -std=gnu++14 -fno-rtti -fno-exceptions -fpermissive -w "
        "-fno-short-enums -fshort-wchar -fexec-charset=CP932 "
        # Metrowerks never reuses the stack slot of a variable whose block has ended, and the
        # game relies on it (e.g. LayoutManager keeps a pointer into such a buffer).
        "-fstack-reuse=none "
        # The game's operator new (JKRHeap) returns null when a heap is full and the code checks
        # for it (e.g. JASMemChunkPool::createNewChunk); GCC would run the constructor on null.
        "-fcheck-new "
        f"-include platform/3ds/include/msl_compat.h {version_defs} {game_includes}"
    )
    host_flags = f"{common} -Wall -I{dkp / 'libctru' / 'include'} -Iplatform/3ds/host -I{(out / 'gen').as_posix()}"

    gxx = quote(bin_dir / f"arm-none-eabi-g++{EXE}")
    gcc = quote(bin_dir / f"arm-none-eabi-gcc{EXE}")

    lines = [
        "# Generated by tools/3ds/configure.py; do not edit.",
        "ninja_required_version = 1.3",
        f"builddir = {ninja_escape(out)}",
        "",
        f"game_flags = {game_flags}",
        f"host_flags = {host_flags}",
        "",
        "rule cxx_game",
        f"  command = {gxx} -MMD -MF $out.d $game_flags -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CXX $in",
        "",
        "rule cc_game",
        f"  command = {gcc} -MMD -MF $out.d $game_flags -x c -std=gnu99 -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CC $in",
        "",
        "rule cxx_host",
        f"  command = {gxx} -MMD -MF $out.d $host_flags -std=gnu++17 -fno-rtti -fno-exceptions -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CXX(host) $in",
        "",
        "rule cc_host",
        f"  command = {gcc} -MMD -MF $out.d $host_flags -std=gnu11 -c $in -o $out",
        "  depfile = $out.d",
        "  deps = gcc",
        "  description = CC(host) $in",
        "",
        "rule link",
        f"  command = {gxx} -specs=3dsx.specs -g {arch} -Wl,--no-enum-size-warning -Wl,--no-wchar-size-warning -Wl,--wrap=sprintf,--wrap=snprintf,--wrap=vsprintf,--wrap=vsnprintf,--wrap=__system_allocateHeaps,--wrap=GPUCMD_Add -Wl,--gc-sections "
        # The replacements in platform/3ds/rvl/anim_math.cpp.
        "-Wl,--wrap=_Z11JMAQuatLerpPK10QuaternionS1_fPS_,--wrap=fmodf,--wrap=gspSubmitGxCommand,"
        "--wrap=_Z25J3DPSCalcInverseTransposePA4_fPA3_f,"
        "--wrap=_ZN12J3DMtxBuffer21calcWeightEnvelopeMtxEv,"
        # The remotes' motion, in platform/3ds/rvl/kpad.cpp.
        "--wrap=_ZN16WPadAcceleration6updateEv,--wrap=_ZN4WPad6updateEv,"
        # Searches by name and along rails, in platform/3ds/rvl/searches.cpp.
        "--wrap=_ZNK21AudSoundNameConverter10getSoundIDEPKc,"
        "--wrap=_ZNK21AudSoundNameConverter10getSoundIDEPKcm,"
        "--wrap=_ZNK10BezierRail22getNearestRailPosCoordERKN9JGeometry5TVec3IfEE,"
        "--wrap=_ZN2MR18calcNearestRailPosEPN9JGeometry5TVec3IfEEPK9LiveActorRKS2_,"
        "--wrap=_ZNK19XanimeResourceTable13findResMotionEPKc,"
        "--wrap=_ZNK19XanimeResourceTable12getGroupInfoEPKc,"
        "--wrap=_ZNK15ActorAnimKeeper9isPlayingEPKc,"
        "--wrap=_ZN2MR25setTextBoxNumberRecursiveEP11LayoutActorPKcl,"
        "--wrap=_ZN14LayoutCoreUtil17setTextBoxMessageEPN4nw4r3lyt7TextBoxEPKw,"
        "--wrap=_ZN8ResTable3addEPKcPvb,--wrap=_ZN8ResTable16newFileInfoTableEm,"
        "--wrap=_ZNK16AreaObjContainer10getManagerEPKc,"
        "--wrap=_ZNK16AreaObjContainer10getAreaObjEPKcRKN9JGeometry5TVec3IfEE,"
        "--wrap=_ZN2MR11StageEffect11getMovingSeEPKc,"
        "--wrap=_ZN2MR11StageEffect20tryStageEffectMovingEP9LiveActorPKc,"
        "--wrap=_ZN12EffectKeeper6updateEv,"
        "--wrap=_ZN12MultiEmitter11initSyncBckEP12XanimePlayerPKclf,"
        "--wrap=_ZN12MultiEmitter10addSyncBckEPK12XanimePlayerPKc,"
        "--wrap=_ZN12MultiEmitter17setContinueBckEndEb,"
        "--wrap=_ZN20PlanetGravityManagerC1EPKc,"
        "--wrap=_ZN2MR28addBaseMatrixFollowerGravityEP16GlobalGravityObjRK12JMapInfoIter,"
        "--wrap=_ZNK20PlanetGravityManager22calcTotalGravityVectorEPN9JGeometry5TVec3IfEE"
        "P11GravityInfoRKS2_mm,"
        "--wrap=_ZN16AreaObjContainerC1EPKc,"
        "--wrap=_ZNK10AreaObjMgr7find_inERKN9JGeometry5TVec3IfEE,"
        "--wrap=_ZN2MR28disconnectToSceneTemporarilyEP7NameObj,"
        "--wrap=_ZN2MR27disconnectToDrawTemporarilyEP7NameObj,"
        "--wrap=_ZN2MR36executeRequirementDisconnectMovementEv,"
        "--wrap=_ZN2MR32executeRequirementDisconnectDrawEv,"
        "--wrap=_ZNK18JPAResourceManager11getResourceEt,"
        "--wrap=_ZNK10JUTNameTab8getIndexEPKc,--wrap=_ZN10JUTNameTabC1EPK7ResNTAB,"
        "--wrap=_ZN10JUTNameTab11setResourceEPK7ResNTAB,"
        "--wrap=_ZN13SingleEmitter4linkEP15ParticleEmitter,"
        "--wrap=_ZN12MultiEmitter7setNameEPKc,"
        "--wrap=_ZN2MR18isRegisteredEffectEPK9LiveActorPKc,"
        # What touches the ground and the walls, in platform/3ds/rvl/collision.cpp.
        "--wrap=_ZN16KCollisionServer11checkSphereEP4FxyzffmPP12KC_PrismDataPfPh,"
        "--wrap=_ZN16KCollisionServer24checkSphereWithThicknessEP4FxyzffmPP12KC_PrismDataPfPhf,"
        "--wrap=_ZNK16KCollisionServer10checkArrowERKN9JGeometry5TVec3IfEES4_PfPhPmPP12"
        "KC_PrismDatam,"
        "--wrap=_ZN8Triangle8fillDataEP14CollisionPartsmP9HitSensor,"
        "--wrap=_ZN16KCollisionServer26calcFarthestVertexDistanceEv,"
        "--wrap=_ZN16KCollisionServer10checkPointEP4FxyzfPf,"
        "--wrap=_ZN26CollisionCategorizedKeeper16checkStrikePointERKN9JGeometry5TVec3IfEEP7Hi"
        "tInfo,"
        "--wrap=_ZN26CollisionCategorizedKeeper15checkStrikeBallERKN9JGeometry5TVec3IfEEfbPK2"
        "4CollisionPartsFilterBasePK18TriangleFilterBase,"
        "--wrap=_ZN26CollisionCategorizedKeeper28checkStrikeBallWithThicknessERKN9JGeometry5T"
        "Vec3IfEEffPK24CollisionPartsFilterBasePK18TriangleFilterBase,"
        "--wrap=_ZN26CollisionCategorizedKeeper15checkStrikeLineERKN9JGeometry5TVec3IfEES4_lP"
        "K24CollisionPartsFilterBasePK18TriangleFilterBase,"
        "--wrap=_ZN26CollisionCategorizedKeeper26createAreaPolygonListArrayEP8TrianglemPN9JG"
        "eometry5TVec3IfEEm,"
        "--wrap=_ZN26CollisionCategorizedKeeper9addToZoneEP14CollisionPartsl,"
        "--wrap=_ZN26CollisionCategorizedKeeper14removeFromZoneEP14CollisionPartsl,"
        "--wrap=_ZN26CollisionCategorizedKeeper11addToGlobalEP14CollisionParts,"
        "--wrap=_ZN26CollisionCategorizedKeeper16removeFromGlobalEP14CollisionParts,"
        "--wrap=_ZN14CollisionParts11resetAllMtxEv,"
        "--wrap=_ZN14CollisionParts11resetAllMtxERKN9JGeometry10TPosition3INS0_9TMatrix34INS0"
        "_10SMatrix34CIfEEEEEE,"
        "--wrap=_ZN14CollisionParts38forceResetAllMtxAndSetUpdateMtxOneTimeEv,"
        "--wrap=_ZN14CollisionParts25updateBoundingSphereRangeEv,"
        "--wrap=_ZN14CollisionParts25updateBoundingSphereRangeEN9JGeometry5TVec3IfEE,"
        "--wrap=_ZN14CollisionParts9updateMtxEv,"
        # The questions of Mario's step, in platform/3ds/rvl/mario_step.cpp.
        "--wrap=_ZN2MR23getFirstPolyOnLineBFastERKN9JGeometry5TVec3IfEES4_PS2_P8Triangle,"
        "--wrap=_ZN2MR23getFirstPolyOnLineToMapEPN9JGeometry5TVec3IfEEP8TriangleRKS2_S7_PK24C"
        "ollisionPartsFilterBasePK18TriangleFilterBase,"
        "--wrap=_ZN5Mario6updateEv,"
        "--wrap=_ZN5Mario19checkBaseTransPointEv,"
        "--wrap=_ZN5Mario14checkHeadPointEv,"
        "--wrap=_ZN5Mario13createAtFieldEbf,"
        "--wrap=_ZN5Mario14calcDistToCeilEb,"
        "--wrap=_ZN5Mario12checkAllWallERKN9JGeometry5TVec3IfEEf,"
        "--wrap=_ZN5Mario16checkPressDamageEv,"
        "--wrap=_ZN5Mario14checkStartSwimEv,"
        "--wrap=_ZN5Mario14calcFrontFloorEv,"
        "--wrap=_ZN5Mario22recordRelativePositionEv,"
        "--wrap=_ZN13MarioAnimator4calcEv,"
        "--wrap=_ZN10XanimeCore10freezeCopyEP12J3DModelDataPS_mm,"
        "--wrap=_ZNK5Mario13getGravityVecEv,--wrap=_ZNK11MarioModule14isAnimationRunEPKc,"
        "--wrap=_ZNK11MarioModule14isInputDisableEv,"
        # Simplified scenery fading over its whole model, in platform/3ds/gx/native.cpp.
        "--wrap=_ZNK10DrawBuffer7drawOpaEv,"
        # Plants at rest, Rosalina's head and materials nobody sees, in
        # platform/3ds/rvl/actor_step.cpp.
        "--wrap=_ZN9LiveActor8movementEv,--wrap=_ZN9LiveActor8calcAnimEv,"
        "--wrap=_ZN13TurnJointCtrl19setCallBackFunctionEv,"
        "--wrap=_ZN17ClippingActorInfo13judgeClippingEv,"
        "--wrap=_ZN12ModelManager8calcAnimEv,--wrap=_ZN2MR14updateMaterialEP9LiveActor,"
        # Effects nobody sees, in platform/3ds/rvl/effects.cpp.
        "--wrap=_ZN14JPABaseEmitter14createParticleEv,"
        "--wrap=_ZN17JPAEmitterManager4calcEh,"
        "--wrap=_ZN21ParticleEmitterHolder28findAvailableParticleEmitterEv,"
        "--wrap=_ZN21ParticleEmitterHolder6updateEb "
        f"-Wl,--section-ordering-file=tools/3ds/hot_functions.ld "
        f"-Wl,-Map,$map @$out.rsp tools/3ds/start_check.ld -L{dkp / 'libctru' / 'lib'} -lcitro3d -lctru -lm -o $out",
        "  rspfile = $out.rsp",
        "  rspfile_content = $in",
        "  description = LINK $out",
        "",
        "rule place",
        f"  command = {quote(sys.executable)} tools/3ds/place_program.py $in $out",
        "  description = PLACE $out",
        "",
        "rule smdh",
        f"  command = {quote(tools_dir / f'smdhtool{EXE}')} --create {quote(APP_TITLE)} {quote(APP_DESCRIPTION)} "
        f"{quote(APP_AUTHOR)} $in $out",
        "  description = SMDH $out",
        "",
        "rule dsx",
        f"  command = {quote(tools_dir / f'3dsxtool{EXE}')} $in $out $smdh_option",
        "  description = 3DSX $out",
        "",
        "rule picasso",
        f"  command = {quote(tools_dir / f'picasso{EXE}')} -o $out $in",
        "  description = PICASSO $in",
        "",
        "rule embed",
        f"  command = {quote(sys.executable)} tools/3ds/embed.py $in $out $name",
        "  description = EMBED $in",
        "",
        "rule check3dsx",
        # devkitARM's nm by its full path, as for the compilers (check_3dsx.find_nm).
        f"  command = {quote(sys.executable)} tools/3ds/check_3dsx.py $in $elf --nm {quote(bin_dir / f'arm-none-eabi-nm{EXE}')} --stamp $out",
        "  description = CHECK $in",
        "",
    ]

    # ##############################################################################################
    # # Sources                                                                                    #
    # #                                                                                            #
    # # Every C and C++ file of the source trees, the reused SDK files, and the shaders (assembled #
    # # with picasso, then embedded as C arrays by embed.py).                                      #
    # ##############################################################################################
    objects = []

    def add_sources(dirs, cxx_rule, cc_rule):
        for d in dirs:
            for src in sorted(Path(d).rglob("*")):
                if src.suffix not in (".cpp", ".c") or src.as_posix() in REPLACED_SOURCES:
                    continue
                obj = out / "obj" / src.with_suffix(".o")
                rule = cxx_rule if src.suffix == ".cpp" else cc_rule
                lines.append(f"build {ninja_escape(obj.as_posix())}: {rule} {ninja_escape(src.as_posix())}")
                objects.append(obj.as_posix())

    add_sources(GAME_SOURCE_DIRS, "cxx_game", "cc_game")
    for src in SDK_SOURCES:
        obj = out / "obj" / Path(src).with_suffix(".o")
        lines.append(f"build {ninja_escape(obj.as_posix())}: cc_game {ninja_escape(src)}")
        objects.append(obj.as_posix())
    # Shaders are compiled with picasso and embedded as C arrays for the host sources.
    # A shader's extra entry points (gx_model0-3.pica for gx.v.pica) follow it on picasso's command
    # line, as one program (shaders/gx.v.pica, "The program and its variants").
    gen = out / "gen"
    shader_headers = []
    for shader in sorted(Path("platform/3ds/host/shaders").glob("*.v.pica")):
        name = shader.name.split(".")[0] + "_shbin"
        shbin = (gen / f"{name}.shbin").as_posix()
        header = (gen / f"{name}.h").as_posix()
        parts = sorted(shader.parent.glob(shader.name.split(".")[0] + "_*.pica"))
        lines.append(f"build {ninja_escape(shbin)}: picasso {ninja_escape(shader.as_posix())}" + "".join(" " + ninja_escape(p.as_posix()) for p in parts))
        lines.append(f"build {ninja_escape(header)}: embed {ninja_escape(shbin)}")
        lines.append(f"  name = {name}")
        shader_headers.append(ninja_escape(header))

    first_host = len(lines)
    add_sources(HOST_SOURCE_DIRS, "cxx_host", "cc_host")
    for i in range(first_host, len(lines)):
        if shader_headers and lines[i].startswith("build "):
            lines[i] += " || " + " ".join(shader_headers)

    # ##############################################################################################
    # # Linking and the .3dsx                                                                      #
    # #                                                                                            #
    # # The ELF, given a size that suits the console's memory (place_program.py), the .3dsx made   #
    # # from it (with an icon only where the development repository has one), and a check that the #
    # # .3dsx loads (check_3dsx.py).                                                               #
    # ##############################################################################################
    linked = (out / "smg_linked.elf").as_posix()  # smg.elf before place_program.py
    elf = (out / "smg.elf").as_posix()
    smdh = (out / "smg.smdh").as_posix()
    dsx = (out / "smg.3dsx").as_posix()
    stamp = (out / "smg.3dsx.checked").as_posix()
    lines += [
        "",
        f"build {ninja_escape(linked)}: link {' '.join(ninja_escape(o) for o in objects)} | tools/3ds/hot_functions.ld tools/3ds/start_check.ld",
        f"  map = {(out / 'smg.map').as_posix()}",
        f"build {ninja_escape(elf)}: place {ninja_escape(linked)} | tools/3ds/place_program.py",
    ]
    # The HOME Menu icon is Nintendo artwork kept only in the development repository
    # (platform/3ds/meta); the public one has none, and its .3dsx is made without an icon. The
    # CIA does not use this: the builder takes the icon and banner from the user's disc.
    icon = Path("platform/3ds/meta/icon.png")
    if icon.is_file():
        lines += [
            f"build {ninja_escape(smdh)}: smdh {icon.as_posix()}",
            f"build {ninja_escape(dsx)}: dsx {ninja_escape(elf)} | {ninja_escape(smdh)}",
            f"  smdh_option = --smdh={smdh}",
        ]
    else:
        lines += [f"build {ninja_escape(dsx)}: dsx {ninja_escape(elf)}", "  smdh_option ="]
    lines += [
        f"build {ninja_escape(stamp)}: check3dsx {ninja_escape(dsx)} | {ninja_escape(elf)}",
        f"  elf = {elf}",
        "",
        f"build objects: phony {' '.join(ninja_escape(o) for o in objects)}",
        f"default {ninja_escape(stamp)}",
        "",
    ]

    out.mkdir(parents=True, exist_ok=True)
    (out / "build.ninja").write_text("\n".join(lines), encoding="utf-8")
    print(f"Wrote {out / 'build.ninja'} ({len(objects)} sources)")


if __name__ == "__main__":
    main()
