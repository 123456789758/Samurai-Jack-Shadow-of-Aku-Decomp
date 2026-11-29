#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GJCE8P",  # 0
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.0"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers
# The game was linked with SN Systems' linker, which differs from mwld:
# - it never dead-strips, nor merges weak data. See tools/mw_object_fixup.py
# - it reached .sdata2 through r13; mwld uses r2. See tools/sda_fixup.py
config.compile_postprocess = config.tools_dir / "mw_object_fixup.py"
config.link_postprocess = config.tools_dir / "sda_fixup.py"

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Dolphin SDK flags (release build, April 2003 SDK).
# The game itself is ProDG-compiled, but Nintendo's prebuilt SDK libraries were
# built with MWCC; these mirror the release flags used by doldecomp/dolsdk2004.
cflags_dolphin = [
    "-nodefaults",
    "-proc gekko",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-enum int",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    "-char unsigned",
    "-maxerrors 1",
    "-nosyspath",
    "-i include",
    "-i include/libc",
    f"-i build/{config.version}/include",
    "-ir src/dolphin",  # Private headers (__os.h, __gx.h, ...)
    "-D__GEKKO__",
    "-DSDK_REVISION=0",
    "-DRELEASE",
]
if args.warn == "all":
    cflags_dolphin.append("-W all")
elif args.warn == "off":
    cflags_dolphin.append("-W off")
elif args.warn == "error":
    cflags_dolphin.append("-W error")
# Some SDK files were built with signed chars (dvd, mtx, CARDOpen, CARDRename)
cflags_dolphin_signed = [*cflags_dolphin, "-char signed"]
# EXIBios was built at a lower optimization level. The flag must be replaced, not
# appended: mwcc combines a later -O3,p with an earlier -O4,p.
cflags_dolphin_O3 = ["-O3,p" if flag == "-O4,p" else flag for flag in cflags_dolphin]

config.linker_version = "GC/1.3.2"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_dolphin,
        "progress_category": "sdk",
        "objects": objects,
    }


# Third-party code compiled with SN Systems ProDG (GCC 2.95), like the game itself
PRODG_VERSION = "ProDG/3.9.3"

# Lua 5.0 (lua.org), configured by src/lua/luauser.h (float numbers, "%.8g").
# include/prodg holds the ProDG 3.9.3 system headers (newlib 1.8.2 / GCC 2.95).
cflags_lua = [
    "-O3",
    "-mcpu=750",
    "-G8",
    "-mps-float",
    "-nostdinc",
    "-I include/prodg",
    "-I src/lua",
    "-include src/lua/luauser.h",
]

# ProDG runtime: SN libsn, libgcc2 (GCC 2.95.3) and newlib libm (fdlibm).
# Sources and per-group flags from the Resident Evil 4 decomp (adonis-singh/re4).
cflags_sn = [
    "-O2",
    "-mfast-cast",
    "-nostdinc",
    "-I include/prodg",
    "-I src/sn",
    "-DNDEBUG=1",
]
cflags_sn_libm = ["-msafe-sda", "-G 1024", "-fno-builtin", "-mstrict-align"]
cflags_sn_libsn = ["-G 0", "-fno-common"]
cflags_sn_libgcc = ["-I src/sn/libgcc2", "-G 1024"]


# newlib 1.8.2 libc (sourceware.org), SN's build: newlib's flags for powerpc-eabi and
# ProDG's own (SN-modified) newlib headers. SN's changes and own files (sn/) follow the RE4
# decomp's reconstruction where it has them; SN's rewritten stdio files were built without
# -mstrict-align (their objects add -mno-strict-align).
cflags_newlib = [
    "-O2",
    "-mstrict-align",
    "-DMISSING_SYSCALL_NAMES",
    "-DMB_CAPABLE",
    "-fno-common",
    "-nostdinc",
    "-I include/prodg",
]

# Bink (RAD Game Tools), built with ProDG 3.5. Function names from the BFBB decomp's map; the
# sources come from the Night of 100 Frights decomp (mitsevox/n100f, see src/bink/README.md).
# -G0: Samurai Jack's Bink addresses all of its globals with lis/addi, even 4-byte ones.
cflags_bink = [
    "-O2",
    "-mcpu=750",
    "-fno-exceptions",
    "-Wno-inline",
    "-nostdinc",
    "-I src/bink",
    "-I include/prodg",
    f"-I build/{config.version}/include",
    "-G0",
]

# Doug Lea's malloc 2.7.2, compiled into the game (same options as Lua).
cflags_dlmalloc = [
    "-O3",
    "-mcpu=750",
    "-G8",
    "-nostdinc",
    "-I include/prodg",
]


# The game (c:/ad/jack/src): C++ with STLport 4.5 in header-only mode, so each file has its own
# copies of the STL templates it uses (SN's linker kept them all).
cflags_game = [
    "-O3",
    "-mcpu=750",
    "-G8",
    "-mps-float",
    "-fno-exceptions",
    "-fno-weak",
    "-nostdinc",
    "-D_STLP_NO_THREADS",
    "-D_STLP_NO_OWN_IOSTREAMS",
    # ProDG has no iostream headers for STLport's wrapper mode (needed by <string>)
    "-D_STLP_NO_IOSTREAMS",
    "-I include/stlport",
    "-I include/prodg",
    "-I src",
]
# A few files were built without automatic inlining: their small functions aren't deferred to the
# end of the file but stay in source order (e.g. elem/bent/gamecube/debug.cpp).
cflags_game_O2 = ["-O2" if flag == "-O3" else flag for flag in cflags_game]
# Game files that include binary data extracted from main.dol (config.yml's `extract`).
cflags_extracted = [f"-I build/{config.version}/include"]


# libm: newlib 1.8.2 fdlibm compiled as C. SN's copy sizes the static arrays (keeping them in
# .sdata2), and its linker keeps the unused static scalar constants, so each file owns all its data.
def SnLibm(name: str) -> Object:
    return Object(Matching, f"sn/fdlibm/{name}.c", extra_cflags=cflags_sn_libm)


def SnLibgcc(name: str) -> Object:
    return Object(Matching, f"sn/{name}.c", extra_cflags=cflags_sn_libgcc)


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        # The game itself (c:/ad/jack/src/jackmain). Files are detected from the DOL; names
        # come from assert paths where the file has one, else unk_<address> (game/ when the
        # directory isn't known).
        "lib": "jackmain",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(NonMatching, "jackmain/unk_800034C0.cpp"),
            Object(NonMatching, "jackmain/unk_80004D5C.cpp"),
            Object(NonMatching, "jackmain/unk_80006514.cpp"),
            Object(NonMatching, "jackmain/unk_8000E52C.cpp"),
            Object(NonMatching, "jackmain/aicombat.cpp"),
            Object(NonMatching, "jackmain/unk_8003F26C.cpp"),
            Object(NonMatching, "jackmain/unk_8004A994.cpp"),
            Object(NonMatching, "jackmain/unk_8004EAC4.cpp"),
            Object(Matching, "jackmain/unk_80059A88.cpp"),
            Object(NonMatching, "jackmain/unk_80059FAC.cpp"),
            Object(NonMatching, "jackmain/unk_8005AC14.cpp"),
            Object(NonMatching, "jackmain/cardmenu.cpp"),
            Object(NonMatching, "jackmain/unk_80062640.cpp", extra_cflags=cflags_extracted),
            Object(NonMatching, "jackmain/unk_800654EC.cpp"),
            Object(NonMatching, "jackmain/unk_80065CA8.cpp"),
            Object(Matching, "jackmain/unk_8006C170.cpp"),
            Object(Matching, "jackmain/unk_8006C36C.cpp"),
            Object(NonMatching, "jackmain/unk_8006C418.cpp"),
            Object(Matching, "jackmain/unk_8006CA04.cpp"),
            Object(Matching, "jackmain/unk_8006CA10.cpp"),
            Object(NonMatching, "jackmain/dynmusic.cpp"),
            Object(NonMatching, "jackmain/unk_8006EC50.cpp"),
            Object(NonMatching, "jackmain/unk_8006F964.cpp"),
            Object(NonMatching, "jackmain/frontend.cpp"),
            Object(NonMatching, "jackmain/game.cpp"),
            Object(Matching, "jackmain/unk_80085230.cpp"),
            Object(NonMatching, "jackmain/unk_800855A8.cpp"),
            Object(NonMatching, "jackmain/unk_80086B44.cpp"),
            Object(NonMatching, "jackmain/unk_80087C70.cpp"),
            Object(NonMatching, "jackmain/JackArmor.cpp"),
            Object(NonMatching, "jackmain/unk_80089A78.cpp"),
            Object(NonMatching, "jackmain/unk_8008A768.cpp", extra_cflags=cflags_extracted),
            Object(NonMatching, "jackmain/unk_8008B878.cpp"),
            Object(NonMatching, "jackmain/unk_8008DA04.cpp"),
            Object(NonMatching, "jackmain/unk_8008F984.cpp"),
            Object(NonMatching, "jackmain/unk_80090AA4.cpp"),
            Object(NonMatching, "jackmain/unk_8009166C.cpp"),
            Object(NonMatching, "jackmain/unk_8009247C.cpp"),
            Object(NonMatching, "jackmain/missiontracker.cpp"),
            Object(Matching, "jackmain/unk_8009627C.cpp"),
            Object(Matching, "jackmain/options.cpp"),
            Object(NonMatching, "jackmain/pausemenu.cpp"),
            Object(NonMatching, "jackmain/unk_80099B2C.cpp"),
            Object(NonMatching, "jackmain/pickup.cpp"),
            Object(NonMatching, "jackmain/pignodes.cpp"),
            Object(NonMatching, "jackmain/unk_800A0344.cpp"),
            Object(NonMatching, "jackmain/unk_800A4E94.cpp", extra_cflags=cflags_extracted),
            Object(Matching, "jackmain/unk_800BF41C.cpp"),
            Object(NonMatching, "jackmain/unk_800BF880.cpp"),
            Object(NonMatching, "jackmain/unk_800C1388.cpp"),
            Object(NonMatching, "jackmain/savegame.cpp"),
            Object(NonMatching, "jackmain/savegamemenu.cpp"),
            Object(NonMatching, "jackmain/unk_800C9BB4.cpp"),
            Object(NonMatching, "jackmain/unk_800CC354.cpp"),
            Object(NonMatching, "jackmain/spawnManager.cpp"),
            Object(NonMatching, "jackmain/species.cpp"),
            Object(NonMatching, "jackmain/unk_800D46E4.cpp"),
            Object(NonMatching, "jackmain/unk_800D63C0.cpp"),
            Object(Matching, "jackmain/unk_800DFEC0.cpp"),
            Object(NonMatching, "jackmain/unk_800E0204.cpp"),
            Object(NonMatching, "jackmain/ui.cpp"),
            Object(NonMatching, "game/unk_800E7480.cpp"),
            Object(NonMatching, "game/unk_800E7FA8.cpp"),
            Object(NonMatching, "game/unk_800E9838.cpp"),
            Object(NonMatching, "game/unk_800EB5EC.cpp"),
            Object(Matching, "game/unk_800ECB38.cpp"),
            Object(NonMatching, "game/unk_800EE050.cpp"),
            Object(NonMatching, "game/unk_800F0344.cpp"),
            Object(NonMatching, "game/unk_800F0768.cpp"),
            Object(NonMatching, "game/unk_800F54D0.cpp"),
        ],
    },
    {
        # Elemental, the game's engine: mud (framework), rancid (renderer), twig, bent (base)
        "lib": "elem",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_game,
        "progress_category": "game",
        "objects": [
            Object(Matching, "elem/mud/camerastack.cpp"),
            Object(NonMatching, "elem/mud/cellportalgraph.cpp"),
            Object(Matching, "elem/mud/configtable.cpp", cflags=cflags_game_O2),
            Object(NonMatching, "elem/mud/unk_800FC630.cpp"),
            Object(Matching, "elem/mud/unk_800FCC7C.cpp"),
            Object(Matching, "elem/mud/unk_800FCEF8.cpp"),
            Object(NonMatching, "elem/mud/unk_800FD5E0.cpp"),
            Object(Matching, "elem/mud/unk_800FD99C.cpp"),
            Object(NonMatching, "elem/mud/unk_800FDB24.cpp"),
            Object(NonMatching, "elem/mud/unk_800FE754.cpp"),
            Object(Matching, "elem/mud/unk_800FEB80.cpp"),
            Object(NonMatching, "elem/mud/unk_800FFE88.cpp"),
            Object(NonMatching, "elem/mud/gameshader.cpp"),
            Object(Matching, "elem/mud/unk_801053E8.cpp"),
            Object(Matching, "elem/mud/unk_80105550.cpp"),
            Object(Matching, "elem/mud/unk_801055C0.cpp"),
            Object(NonMatching, "elem/mud/unk_80107440.cpp"),
            Object(NonMatching, "elem/mud/unk_80107BB0.cpp"),
            Object(NonMatching, "elem/mud/unk_80107F98.cpp"),
            Object(NonMatching, "elem/mud/unk_80108BA0.cpp"),
            Object(Matching, "elem/mud/unk_80108FD0.cpp"),
            Object(Matching, "elem/mud/unk_801097B0.cpp"),
            Object(NonMatching, "elem/mud/unk_801099C4.cpp"),
            Object(NonMatching, "elem/mud/unk_80109E6C.cpp"),
            Object(NonMatching, "elem/mud/unk_8010A5D0.cpp"),
            Object(NonMatching, "elem/mud/nodegraph.cpp"),
            Object(NonMatching, "elem/mud/nodemenu.cpp"),
            Object(NonMatching, "elem/mud/unk_80114CD4.cpp"),
            Object(NonMatching, "elem/mud/unk_80116DBC.cpp"),
            Object(NonMatching, "elem/mud/particlething.cpp"),
            Object(NonMatching, "elem/mud/unk_8011FDF4.cpp"),
            Object(NonMatching, "elem/mud/pcomponents.cpp"),
            Object(NonMatching, "elem/mud/platform.cpp"),
            Object(NonMatching, "elem/mud/platformnode.cpp"),
            Object(NonMatching, "elem/mud/unk_80129D5C.cpp"),
            Object(NonMatching, "elem/mud/unk_8012D558.cpp"),
            Object(NonMatching, "elem/mud/unk_8012E958.cpp"),
            Object(NonMatching, "elem/mud/unk_80130518.cpp"),
            Object(NonMatching, "elem/mud/unk_80132524.cpp"),
            Object(NonMatching, "elem/mud/Renderer.cpp"),
            Object(NonMatching, "elem/mud/unk_801362A4.cpp"),
            Object(NonMatching, "elem/mud/unk_8013864C.cpp"),
            Object(NonMatching, "elem/mud/ResourceFile.cpp"),
            Object(NonMatching, "elem/mud/resourcemanager.cpp"),
            Object(NonMatching, "elem/mud/unk_8013F2F8.cpp"),
            Object(NonMatching, "elem/mud/unk_8013F730.cpp"),
            Object(Matching, "elem/mud/unk_80140190.cpp"),
            Object(NonMatching, "elem/mud/shared.cpp"),
            Object(NonMatching, "elem/mud/sim.cpp"),
            Object(NonMatching, "elem/unk_801435C8.cpp"),
            Object(NonMatching, "elem/unk_80145348.cpp"),
            Object(NonMatching, "elem/unk_80147104.cpp"),
            Object(NonMatching, "elem/unk_8014928C.cpp"),
            Object(Matching, "elem/unk_8014AA04.cpp"),
            Object(NonMatching, "elem/unk_8014B978.cpp"),
            Object(Matching, "elem/unk_8014BEAC.cpp"),
            Object(NonMatching, "elem/mud/gamecube/memcard.cpp"),
            Object(NonMatching, "elem/mud/gamecube/unk_8014FA34.cpp"),
            Object(NonMatching, "elem/mud/gamecube/soundchan.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/mud/gamecube/streaming-lowlevel.cpp"),
            Object(NonMatching, "elem/mud/audioducking.cpp"),
            Object(NonMatching, "elem/mud/unk_80153C68.cpp"),
            Object(NonMatching, "elem/mud/unk_80155148.cpp"),
            Object(Matching, "elem/mud/unk_80156398.cpp"),
            Object(NonMatching, "elem/mud/effectGraph.cpp"),
            Object(NonMatching, "elem/mud/effectnode.cpp"),
            Object(Matching, "elem/unk_80158FAC.cpp"),
            Object(NonMatching, "elem/unk_801592AC.cpp"),
            Object(Matching, "elem/unk_8015A22C.cpp"),
            Object(Matching, "elem/unk_8015A394.cpp"),
            Object(Matching, "elem/unk_8015A568.cpp"),
            Object(NonMatching, "elem/unk_8015A5F0.cpp"),
            Object(NonMatching, "elem/unk_8015AE30.cpp"),
            Object(NonMatching, "elem/unk_8015D6A8.cpp"),
            Object(Matching, "elem/unk_8015DA50.cpp"),
            Object(Matching, "elem/unk_8015E928.cpp"),
            Object(NonMatching, "elem/unk_8015E9EC.cpp"),
            Object(NonMatching, "elem/unk_8015EC1C.cpp"),
            Object(NonMatching, "elem/unk_8015FB00.cpp"),
            Object(NonMatching, "elem/unk_801605F4.cpp"),
            Object(Matching, "elem/unk_801647CC.cpp"),
            Object(NonMatching, "elem/rancid/gamecube/rancid.cpp", cflags=cflags_game_O2),
            Object(NonMatching, "elem/unk_801697F4.cpp"),
            Object(NonMatching, "elem/unk_8016AD5C.cpp", cflags=cflags_game_O2),
            Object(NonMatching, "elem/unk_8016C46C.cpp"),
            Object(Matching, "elem/unk_8016CECC.cpp"),
            Object(NonMatching, "elem/unk_8016CF20.cpp"),
            Object(NonMatching, "elem/unk_8016EB18.cpp"),
            Object(NonMatching, "elem/unk_8023EB28.cpp"),
            Object(NonMatching, "elem/unk_8016F504.cpp"),
            Object(NonMatching, "elem/unk_80170590.cpp"),
            Object(Matching, "elem/unk_801708C0.cpp"),
            Object(NonMatching, "elem/unk_80171F9C.cpp"),
            Object(NonMatching, "elem/twig/Resource.cpp"),
            Object(Matching, "elem/twig/table.cpp"),
            Object(NonMatching, "elem/unk_80174594.cpp"),
            Object(NonMatching, "elem/bent/unk_8017CF2C.cpp"),
            Object(NonMatching, "elem/bent/unk_8017E22C.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/bent/unk_80180B00.cpp"),
            Object(Matching, "elem/bent/circular.cpp"),
            Object(Matching, "elem/bent/unk_801821CC.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/bent/unk_8018246C.cpp"),
            Object(Matching, "elem/bent/unk_80182A08.cpp"),
            Object(Matching, "elem/bent/unk_801831B8.cpp"),
            Object(Matching, "elem/bent/unk_801844C4.cpp"),
            Object(NonMatching, "elem/bent/unk_80184DD0.cpp"),
            Object(NonMatching, "elem/bent/unk_80187000.cpp"),
            Object(NonMatching, "elem/bent/unk_80187B50.cpp"),
            Object(Matching, "elem/bent/unk_8018A2F4.cpp"),
            Object(NonMatching, "elem/bent/unk_8018A2F8.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/bent/unk_8018BA3C.cpp"),
            Object(Matching, "elem/bent/memdebug_common.cpp"),
            Object(Matching, "elem/bent/unk_8018BE6C.cpp"),
            Object(Matching, "elem/bent/unk_8018C6F0.cpp"),
            Object(NonMatching, "elem/bent/unk_8018C784.cpp"),
            Object(Matching, "elem/bent/packablepool.cpp"),
            Object(Matching, "elem/bent/unk_8018D1C4.cpp"),
            Object(Matching, "elem/bent/unk_8018D264.cpp"),
            Object(NonMatching, "elem/bent/unk_8018D6C8.cpp", cflags=cflags_game_O2),
            Object(NonMatching, "elem/bent/unk_8018F7D0.cpp"),
            Object(Matching, "elem/bent/unk_80190F58.cpp"),
            Object(Matching, "elem/bent/unk_80191A1C.cpp"),
            Object(Matching, "elem/bent/unk_80191CA8.cpp"),
            Object(Matching, "elem/bent/unk_801920F4.cpp"),
            Object(Matching, "elem/bent/unk_80192DE8.cpp"),
            Object(Matching, "elem/bent/timer.cpp"),
            Object(Matching, "elem/bent/unk_80193B24.cpp"),
            Object(Matching, "elem/bent/unk_80194040.cpp"),
            Object(Matching, "elem/bent/vallocator.cpp"),
            Object(NonMatching, "elem/bent/unk_80194800.cpp"),
            Object(NonMatching, "elem/bent/unk_801960B8.cpp"),
            Object(NonMatching, "elem/bent/gamecube/debug.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/bent/gamecube/disk.cpp"),
            Object(Matching, "elem/bent/gamecube/unk_80197828.cpp"),
            Object(NonMatching, "elem/bent/gamecube/unk_80198E48.cpp", cflags=cflags_game_O2),
            Object(Matching, "elem/bent/gamecube/unk_801992F4.cpp"),
        ],
    },
    {
        "lib": "lua",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_lua,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "lua/lauxlib.c"),
            Object(Matching, "lua/lbaselib.c"),
            Object(Matching, "lua/ldblib.c"),
            Object(Matching, "lua/lmathlib.c"),
            Object(Matching, "lua/lstrlib.c"),
            Object(Matching, "lua/ltablib.c"),
            Object(Matching, "lua/lapi.c"),
            Object(Matching, "lua/ldebug.c"),
            Object(Matching, "lua/ldo.c"),
            Object(Matching, "lua/ldump.c"),
            Object(Matching, "lua/lfunc.c"),
            Object(Matching, "lua/lgc.c"),
            Object(Matching, "lua/lmem.c"),
            Object(Matching, "lua/lobject.c"),
            Object(Matching, "lua/lopcodes.c"),
            Object(Matching, "lua/lparser.c"),
            Object(Matching, "lua/lstate.c"),
            Object(Matching, "lua/lstring.c"),
            Object(Matching, "lua/ltable.c"),
            Object(Matching, "lua/ltm.c"),
            Object(Matching, "lua/lundump.c"),
            Object(Matching, "lua/lvm.c"),
            Object(Matching, "lua/lzio.c"),
            # the game's Lua allocator (C++, file name unknown)
            Object(Matching, "lua/unk_801AC9E4.cpp", cflags=cflags_game),
            Object(Matching, "lua/lcode.c"),
            Object(Matching, "lua/llex.c"),
        ],
    },
    {
        "lib": "sn",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_sn,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "sn/__start.c"),
            Object(Matching, "sn/crt0.c", extra_cflags=cflags_sn_libsn),
            Object(Matching, "sn/ppcdown.c"),
            Object(Matching, "sn/fileserver.c"),
            Object(Matching, "sn/proview.c"),
            Object(Matching, "sn/unk_801B4094.c"),
            Object(Matching, "sn/tealeaf.c"),
            Object(Matching, "sn/FSasync.c", extra_cflags=cflags_sn_libsn),
            Object(Matching, "sn/sndvd.c", extra_cflags=cflags_sn_libsn),
            Object(Matching, "sn/__main.c", extra_cflags=["-I src/sn/libgcc2", "-G 0"]),
            SnLibgcc("_ashldi3"),
            SnLibgcc("_ashrdi3"),
            SnLibgcc("_cmpdi2"),
            SnLibgcc("_divdi3"),
            SnLibgcc("_exit"),
            SnLibgcc("_floatdisf"),
            SnLibgcc("_lshrdi3"),
            SnLibgcc("_moddi3"),
            SnLibgcc("_pure"),
            SnLibgcc("_udivdi3"),
            SnLibgcc("_umoddi3"),
            Object(Matching, "sn/_eh.c", extra_cflags=["-I src/sn/libgcc2", "-G 0"]),
            SnLibm("e_fmod"),
            SnLibm("s_ceil"),
            SnLibm("s_floor"),
            SnLibm("ef_acos"),
            SnLibm("ef_asin"),
            SnLibm("ef_atan2"),
            SnLibm("ef_exp"),
            SnLibm("ef_fmod"),
            SnLibm("ef_log"),
            SnLibm("ef_log10"),
            SnLibm("ef_pow"),
            SnLibm("ef_sqrt"),
            SnLibm("sf_atan"),
            SnLibm("sf_ceil"),
            SnLibm("sf_cos"),
            SnLibm("sf_fabs"),
            SnLibm("sf_floor"),
            SnLibm("sf_frexp"),
            SnLibm("sf_ldexp"),
            SnLibm("sf_sin"),
            SnLibm("sf_tan"),
            SnLibm("sf_finite"),
            SnLibm("sf_copysign"),
            SnLibm("sf_scalbn"),
            SnLibm("kf_cos"),
            SnLibm("kf_sin"),
            SnLibm("kf_tan"),
            SnLibm("ef_rem_pio2"),
            SnLibm("kf_rem_pio2"),
            Object(Matching, "sn/dummy.c", extra_cflags=cflags_sn_libsn),
        ],
    },
    {
        "lib": "newlib",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_newlib,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "newlib/libc/ctype/ctype_.c"),
            Object(Matching, "newlib/libc/ctype/isalpha.c"),
            Object(Matching, "newlib/libc/ctype/_tolower.c"),
            Object(Matching, "newlib/libc/ctype/_toupper.c"),
            Object(Matching, "newlib/libc/errno/errno.c"),
            Object(Matching, "newlib/libc/reent/impure.c"),
            Object(Matching, "newlib/libc/sn/sn_buf.c"),
            Object(Matching, "newlib/libc/stdio/fclose.c"),
            Object(Matching, "newlib/libc/stdio/fflush.c"),
            Object(Matching, "newlib/libc/stdio/fgets.c"),
            Object(Matching, "newlib/libc/stdio/fopen.c", extra_cflags=["-mno-strict-align"]),
            Object(Matching, "newlib/libc/stdio/fprintf.c"),
            Object(Matching, "newlib/libc/stdio/fputs.c", extra_cflags=["-mno-strict-align"]),
            Object(Matching, "newlib/libc/stdio/fread.c"),
            Object(Matching, "newlib/libc/stdio/fseek.c"),
            Object(Matching, "newlib/libc/stdio/fvwrite.c"),
            Object(Matching, "newlib/libc/stdio/fwalk.c"),
            Object(Matching, "newlib/libc/stdio/fwrite.c", extra_cflags=["-mno-strict-align"]),
            Object(Matching, "newlib/libc/stdio/makebuf.c"),
            Object(Matching, "newlib/libc/stdio/printf.c"),
            Object(Matching, "newlib/libc/stdio/puts.c"),
            Object(Matching, "newlib/libc/stdio/refill.c"),
            Object(Matching, "newlib/libc/stdio/rget.c"),
            Object(Matching, "newlib/libc/stdio/sprintf.c"),
            Object(Matching, "newlib/libc/stdio/stdio.c"),
            Object(Matching, "newlib/libc/stdio/ungetc.c"),
            Object(Matching, "newlib/libc/stdio/vsprintf.c"),
            Object(Matching, "newlib/libc/stdio/vsnprintf.c"),
            Object(Matching, "newlib/libc/stdio/wsetup.c"),
            Object(Matching, "newlib/libc/stdlib/abort.c"),
            Object(Matching, "newlib/libc/stdlib/atexit.c"),
            Object(Matching, "newlib/libc/stdlib/atof.c"),
            Object(Matching, "newlib/libc/stdlib/atoi.c"),
            Object(Matching, "newlib/libc/stdlib/exit.c"),
            Object(Matching, "newlib/libc/stdlib/getenv.c"),
            Object(Matching, "newlib/libc/stdlib/getenv_r.c"),
            Object(Matching, "newlib/libc/stdlib/rand.c"),
            Object(Matching, "newlib/libc/sn/sn_malloc.c"),
            Object(Matching, "newlib/libc/stdlib/strdup.c"),
            Object(Matching, "newlib/libc/sn/strtod2.c"),
            Object(Matching, "newlib/libc/unk_801B916C.c"),
            Object(Matching, "newlib/libc/stdlib/strtoul.c"),
            Object(Matching, "newlib/libc/string/memchr.c"),
            Object(Matching, "newlib/libc/string/memcmp.c"),
            Object(Matching, "newlib/libc/string/memcpy.c"),
            Object(Matching, "newlib/libc/string/memmove.c"),
            Object(Matching, "newlib/libc/string/memset.c"),
            Object(Matching, "newlib/libc/string/strcasecmp.c"),
            Object(Matching, "newlib/libc/string/strcat.c"),
            Object(Matching, "newlib/libc/string/strchr.c"),
            Object(Matching, "newlib/libc/string/strcmp.c"),
            Object(Matching, "newlib/libc/string/strcoll.c"),
            Object(Matching, "newlib/libc/string/strcpy.c"),
            Object(Matching, "newlib/libc/string/strcspn.c"),
            Object(Matching, "newlib/libc/string/strerror.c"),
            Object(Matching, "newlib/libc/string/strlen.c"),
            Object(Matching, "newlib/libc/string/strncasecmp.c"),
            Object(Matching, "newlib/libc/string/strncat.c"),
            Object(Matching, "newlib/libc/string/strncmp.c"),
            Object(Matching, "newlib/libc/string/strncpy.c"),
            Object(Matching, "newlib/libc/string/strpbrk.c"),
            Object(Matching, "newlib/libc/string/strstr.c"),
            Object(Matching, "newlib/libc/string/strtok.c"),
            Object(Matching, "newlib/libc/string/strtok_r.c"),
            Object(Matching, "newlib/libc/string/u_strerr.c"),
            Object(Matching, "newlib/libc/machine/powerpc/setjmp.c"),
            Object(Matching, "newlib/libc/stdio/vfprintf.c", extra_cflags=["-mno-strict-align"]),
            Object(Matching, "newlib/libc/sn/vfiprintf.c", extra_cflags=["-mno-strict-align"]),
            Object(Matching, "newlib/libc/stdlib/strtol.c"),
            Object(Matching, "newlib/libc/ctype/isdigit.c"),
            Object(Matching, "newlib/libc/ctype/isspace.c"),
            Object(Matching, "newlib/libc/locale/locale.c"),
            Object(Matching, "newlib/libc/sn/math_support.c", extra_cflags=["-I src/sn"]),
            Object(Matching, "newlib/libc/reent/closer.c"),
            Object(Matching, "newlib/libc/reent/fstatr.c"),
            Object(Matching, "newlib/libc/reent/lseekr.c"),
            Object(Matching, "newlib/libc/reent/openr.c"),
            Object(Matching, "newlib/libc/reent/readr.c"),
            Object(Matching, "newlib/libc/reent/writer.c"),
            Object(Matching, "newlib/libc/stdio/flags.c"),
            Object(Matching, "newlib/libc/stdlib/environ.c"),
            Object(Matching, "newlib/libc/stdlib/envlock.c"),
            Object(Matching, "newlib/libc/stdlib/mbtowc_r.c"),
            Object(Matching, "newlib/libc/stdio/vprintf.c"),
        ],
    },
    {
        "lib": "bink",
        "mw_version": "ProDG/3.5",
        "cflags": cflags_bink,
        "progress_category": "lib",
        "objects": [
            Object(NonMatching, "bink/ngcsnd.c"),
            Object(NonMatching, "bink/binkread.c"),
            Object(Matching, "bink/ngcfile.c"),
            Object(Matching, "bink/unk_801C7EB8.c"),
            Object(NonMatching, "bink/yuv.cpp"),
            Object(Matching, "bink/binkacd.c"),
            Object(Matching, "bink/radcb.c"),
            Object(Matching, "bink/expand.c"),
            Object(Matching, "bink/popmal.c"),
            Object(Matching, "bink/ngcrgb.c"),
            Object(Matching, "bink/ngcyuy2.c"),
            Object(Matching, "bink/fft.c"),
            Object(Matching, "bink/dct.c"),
            Object(Matching, "bink/bitplane.c"),
            Object(Matching, "bink/binkngc.c"),
            Object(Matching, "bink/varbits.c"),
        ],
    },
    {
        "lib": "dlmalloc",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_dlmalloc,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "dlmalloc/malloc.c"),
        ],
    },
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/amcstubs/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "OdemuExi2",
        [
            # Deferred inlining: the functions come out in reverse source order.
            Object(Matching, "dolphin/OdemuExi2/DebuggerDriver.c", cflags=[*cflags_dolphin, "-inline deferred"]),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/ar/ar.c"),
            Object(Matching, "dolphin/ar/arq.c"),
        ],
    ),
    DolphinLib(
        "ax",
        [
            Object(Matching, "dolphin/ax/AX.c"),
            Object(Matching, "dolphin/ax/AXAlloc.c"),
            Object(Matching, "dolphin/ax/AXAux.c"),
            Object(Matching, "dolphin/ax/AXCL.c"),
            Object(Matching, "dolphin/ax/AXOut.c"),
            Object(Matching, "dolphin/ax/AXSPB.c"),
            Object(Matching, "dolphin/ax/AXVPB.c"),
            # data only (the compressor table and the DSP microcode), kept as asm
            Object(Matching, "dolphin/ax/AXComp.c"),
            Object(Matching, "dolphin/ax/DSPCode.c"),
            Object(Matching, "dolphin/ax/AXProf.c"),
        ],
    ),
    DolphinLib(
        "axart",
        [
            Object(Matching, "dolphin/axart/axart.c"),
            Object(Matching, "dolphin/axart/axartsound.c"),
            Object(Matching, "dolphin/axart/axartcents.c"),
            Object(Matching, "dolphin/axart/axartenv.c"),
            Object(Matching, "dolphin/axart/axartlfo.c"),
            Object(Matching, "dolphin/axart/axart3d.c"),
            Object(Matching, "dolphin/axart/axartlpf.c"),
        ],
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/card/CARDBios.c"),
            Object(Matching, "dolphin/card/CARDBlock.c"),
            Object(Matching, "dolphin/card/CARDDir.c"),
            Object(Matching, "dolphin/card/CARDCheck.c"),
            Object(Matching, "dolphin/card/CARDMount.c"),
            Object(Matching, "dolphin/card/CARDFormat.c"),
            Object(Matching, "dolphin/card/CARDOpen.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/card/CARDCreate.c"),
            Object(Matching, "dolphin/card/CARDRead.c"),
            Object(Matching, "dolphin/card/CARDWrite.c"),
            Object(Matching, "dolphin/card/CARDDelete.c"),
            Object(Matching, "dolphin/card/CARDStat.c"),
            Object(Matching, "dolphin/card/CARDNet.c"),
            Object(Matching, "dolphin/card/CARDUnlock.c"),
            Object(Matching, "dolphin/card/CARDRdwr.c"),
            Object(Matching, "dolphin/card/CARDStatEx.c"),
        ],
    ),
    DolphinLib(
        "db",
        [
            Object(Matching, "dolphin/db/db.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/dsp/dsp.c"),
            Object(Matching, "dolphin/dsp/dsp_debug.c"),
            Object(Matching, "dolphin/dsp/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(Matching, "dolphin/mix/mix.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/mtx/mtx.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/mtx/mtx44.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/mtx/vec.c"),
        ],
    ),
    {
        **DolphinLib(
            "dvd",
            [
                Object(Matching, "dolphin/dvd/dvdqueue.c"),
                Object(Matching, "dolphin/dvd/dvdfs.c"),
                Object(Matching, "dolphin/dvd/dvd.c"),
                Object(Matching, "dolphin/dvd/dvdlow.c"),
                Object(Matching, "dolphin/dvd/dvderror.c"),
                Object(Matching, "dolphin/dvd/dvdidutils.c"),
                Object(Matching, "dolphin/dvd/dvdFatal.c"),
                Object(Matching, "dolphin/dvd/fstload.c"),
            ],
        ),
        "cflags": cflags_dolphin_signed,
    },
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/os/OS.c"),
            Object(Matching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSAlloc.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(Matching, "dolphin/os/OSFatal.c"),
            Object(Matching, "dolphin/os/OSFont.c", cflags=cflags_dolphin_signed),
            Object(Matching, "dolphin/os/OSInterrupt.c"),
            Object(Matching, "dolphin/os/OSLink.c"),
            Object(Matching, "dolphin/os/OSMemory.c"),
            Object(Matching, "dolphin/os/OSMutex.c"),
            Object(Matching, "dolphin/os/OSReset.c"),
            Object(Matching, "dolphin/os/OSResetSW.c"),
            Object(Matching, "dolphin/os/OSRtc.c"),
            Object(Matching, "dolphin/os/OSSemaphore.c"),
            Object(Matching, "dolphin/os/OSSync.c"),
            Object(Matching, "dolphin/os/OSThread.c"),
            Object(Matching, "dolphin/os/OSTime.c"),
            Object(Matching, "dolphin/os/__ppc_eabi_init.c"),
            Object(Matching, "dolphin/os/OSReboot.c"),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/ai/ai.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/gx/GXInit.c"),
            Object(Matching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(Matching, "dolphin/gx/GXDisplayList.c"),
            Object(Matching, "dolphin/gx/GXBump.c"),
            Object(Matching, "dolphin/gx/GXTransform.c"),
            Object(Matching, "dolphin/gx/GXPerf.c"),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/base/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/pad/Padclamp.c"),
            Object(Matching, "dolphin/pad/Pad.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            Object(Matching, "dolphin/exi/EXIBios.c", cflags=cflags_dolphin_O3),
            Object(Matching, "dolphin/exi/EXIUart.c", cflags=cflags_dolphin_signed),
        ],
    ),
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/vi/vi.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/si/SIBios.c"),
            Object(Matching, "dolphin/si/SISamplingRate.c"),
        ],
    ),
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
    ProgressCategory("lib", "Third-Party Libraries"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
