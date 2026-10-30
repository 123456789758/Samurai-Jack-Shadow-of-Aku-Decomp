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

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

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
# ProDG's own (SN-modified) newlib headers. Only the files SN left unchanged are here.
cflags_newlib = [
    "-O2",
    "-mstrict-align",
    "-DMISSING_SYSCALL_NAMES",
    "-nostdinc",
    "-I include/prodg",
]

# Bink (RAD Game Tools), built with ProDG 3.5. Function names from the BFBB decomp's map.
cflags_bink = [
    "-O2",
    "-mcpu=750",
    "-fno-exceptions",
    "-Wno-inline",
    "-nostdinc",
    "-I src/bink",
    "-G4",
]

# Doug Lea's malloc 2.7.2, compiled into the game (same options as Lua).
cflags_dlmalloc = [
    "-O3",
    "-mcpu=750",
    "-G8",
    "-nostdinc",
    "-I include/prodg",
]


# libm: newlib 1.8.2 fdlibm compiled as C. SN's copy sizes the static arrays (keeping them in
# .sdata2), and its linker keeps the unused static scalar constants, so each file owns all its data.
def SnLibm(name: str) -> Object:
    return Object(Matching, f"sn/fdlibm/{name}.c", extra_cflags=cflags_sn_libm)


def SnLibgcc(name: str) -> Object:
    return Object(Matching, f"sn/{name}.c", extra_cflags=cflags_sn_libgcc)


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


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
        "lib": "lua",
        "mw_version": PRODG_VERSION,
        "cflags": cflags_lua,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "lua/lauxlib.c"),
            Object(NonMatching, "lua/lbaselib.c"),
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
            Object(NonMatching, "lua/lmem.c"),
            Object(Matching, "lua/lobject.c"),
            Object(Matching, "lua/lparser.c"),
            Object(Matching, "lua/lstate.c"),
            Object(Matching, "lua/lstring.c"),
            Object(Matching, "lua/ltable.c"),
            Object(Matching, "lua/ltm.c"),
            Object(Matching, "lua/lundump.c"),
            Object(Matching, "lua/lvm.c"),
            Object(Matching, "lua/lzio.c"),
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
            Object(Matching, "newlib/libc/ctype/isalpha.c"),
            Object(Matching, "newlib/libc/ctype/_tolower.c"),
            Object(Matching, "newlib/libc/ctype/_toupper.c"),
            Object(Matching, "newlib/libc/stdio/fgets.c"),
            Object(Matching, "newlib/libc/stdio/fvwrite.c"),
            Object(Matching, "newlib/libc/stdio/fwalk.c"),
            Object(Matching, "newlib/libc/stdio/printf.c"),
            Object(Matching, "newlib/libc/stdio/rget.c"),
            Object(Matching, "newlib/libc/stdio/sprintf.c"),
            Object(Matching, "newlib/libc/stdio/stdio.c"),
            Object(Matching, "newlib/libc/stdlib/atexit.c"),
            Object(Matching, "newlib/libc/stdlib/atoi.c"),
            Object(Matching, "newlib/libc/stdlib/exit.c"),
            Object(Matching, "newlib/libc/stdlib/getenv_r.c"),
            Object(Matching, "newlib/libc/stdlib/rand.c"),
            Object(Matching, "newlib/libc/string/memchr.c"),
            Object(Matching, "newlib/libc/string/memcmp.c"),
            Object(Matching, "newlib/libc/string/memcpy.c"),
            Object(Matching, "newlib/libc/string/memmove.c"),
            Object(Matching, "newlib/libc/string/memset.c"),
            Object(Matching, "newlib/libc/string/strcasecmp.c"),
            Object(Matching, "newlib/libc/string/strcat.c"),
            Object(Matching, "newlib/libc/string/strchr.c"),
            Object(Matching, "newlib/libc/string/strcmp.c"),
            Object(Matching, "newlib/libc/string/strcpy.c"),
            Object(Matching, "newlib/libc/string/strcspn.c"),
            Object(Matching, "newlib/libc/string/strlen.c"),
            Object(Matching, "newlib/libc/string/strncasecmp.c"),
            Object(Matching, "newlib/libc/string/strncat.c"),
            Object(Matching, "newlib/libc/string/strncmp.c"),
            Object(Matching, "newlib/libc/string/strncpy.c"),
            Object(Matching, "newlib/libc/string/strpbrk.c"),
            Object(Matching, "newlib/libc/string/strstr.c"),
            Object(Matching, "newlib/libc/string/strtok.c"),
            Object(Matching, "newlib/libc/string/strtok_r.c"),
            Object(Matching, "newlib/libc/ctype/isdigit.c"),
            Object(Matching, "newlib/libc/ctype/isspace.c"),
            Object(Matching, "newlib/libc/reent/closer.c"),
            Object(Matching, "newlib/libc/reent/fstatr.c"),
            Object(Matching, "newlib/libc/reent/openr.c"),
            Object(Matching, "newlib/libc/stdio/flags.c"),
            Object(Matching, "newlib/libc/stdio/vprintf.c"),
        ],
    },
    {
        "lib": "bink",
        "mw_version": "ProDG/3.5",
        "cflags": cflags_bink,
        "progress_category": "lib",
        "objects": [
            Object(Matching, "bink/radcb.c"),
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
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "progress_category": "sdk",  # str | List[str]
        "objects": [
            Object(NonMatching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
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
            Object(NonMatching, "dolphin/OdemuExi2/DebuggerDriver.c"),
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
                Object(NonMatching, "dolphin/dvd/dvdfs.c"),
                Object(NonMatching, "dolphin/dvd/dvd.c"),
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
            Object(NonMatching, "dolphin/os/OSAlarm.c"),
            Object(Matching, "dolphin/os/OSAlloc.c"),
            Object(Matching, "dolphin/os/OSArena.c"),
            Object(Matching, "dolphin/os/OSAudioSystem.c"),
            Object(Matching, "dolphin/os/OSCache.c"),
            Object(Matching, "dolphin/os/OSContext.c"),
            Object(Matching, "dolphin/os/OSError.c"),
            Object(NonMatching, "dolphin/os/OSFatal.c"),
            Object(NonMatching, "dolphin/os/OSFont.c", cflags=cflags_dolphin_signed),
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
            Object(NonMatching, "dolphin/gx/GXFifo.c"),
            Object(Matching, "dolphin/gx/GXAttr.c"),
            Object(Matching, "dolphin/gx/GXMisc.c"),
            Object(Matching, "dolphin/gx/GXGeometry.c"),
            Object(Matching, "dolphin/gx/GXFrameBuf.c"),
            Object(Matching, "dolphin/gx/GXLight.c"),
            Object(Matching, "dolphin/gx/GXTexture.c"),
            Object(Matching, "dolphin/gx/GXTev.c"),
            Object(Matching, "dolphin/gx/GXPixel.c"),
            Object(NonMatching, "dolphin/gx/GXDisplayList.c"),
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
