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
import re
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    build_include_path,
    calculate_progress,
    generate_build,
    is_windows,
    normalize_configure_args,
    prepare_build_sha_manifest,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GUPE8P",  # 0
    "GUPJ8P",  # 1
    "GUPP8P",  # 2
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
config.configure_args = normalize_configure_args(sys.argv[1:], parser, args.mode)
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
config.dtk_tag = "v1.8.4"
config.objdiff_tag = "v3.8.3"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.build_check_sha_path = prepare_build_sha_manifest(config)
build_include = build_include_path(config)
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I {build_include}",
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

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = [config.check_sha_path]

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
    f"-i {build_include}",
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

# Game and CRI middleware flags: the base flags plus the C library headers in include/libc.
cflags_game = [
    *cflags_base,
    "-i include/libc",
]

# The MSL C, math and C++ library headers. The C++ units built with cflags_game_cpp or cflags_csd,
# Game/fn_8041116C.cpp and Game/fn_80420724.cpp (for <cmath>) and CRI/dct_ac.c (for MSL's <math.h>)
# search them in place of include/libc; other C game code and the other fn_8040 C++ helpers
# (cflags_game) keep the C declarations in include/libc.
msl_includes = [
    "-i src/PowerPC_EABI_Support",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
]

# Game C++: the original carries MWCC RTTI type infos for its classes and is optimized for size
# (saving register pairs with stmw/lmw). Only functions marked inline are inlined, and only those
# whose bodies call no other inline function (level=1): a constructor that just stores three floats
# is inlined into a static initializer, while weak_ptr's converting constructor, whose body calls
# weak_count's inline constructor, is never inlined and leaves a local copy in each unit that uses
# it. Inlining is deferred: functions are emitted in reverse definition order, and the RTTI names
# are pooled before the function literals.
cflags_game_cpp = [
    *cflags_base,
    *msl_includes,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-RTTI on",
    "-inline noauto,level=1,deferred",
]

# Effect commands have C++ exception tables, RTTI in .data and float literals in .rodata.
# Matching workaround: vector command constructors address each literal independently;
# data pooling instead introduces a shared constant-base register. Revisit when the original
# effect unit's compiler settings are recovered.
cflags_effect = [
    *cflags_game_cpp,
    "-Cpp_exceptions on",
    "-sdata 0",
    "-sdata2 0",
    "-pool off",
]

# RW3 GlobalParam addresses RTTI and its vtable through a shared data base.
# Keep default pooling with the effect exception and section settings.
cflags_effect_rw3 = [
    *cflags_game_cpp,
    "-Cpp_exceptions on",
    "-sdata 0",
    "-sdata2 0",
]

# Sega's GameCube AX sound library (gcax*.c): optimized for size with stmw/lmw, read-only strings,
# and deferred inlining of only the functions marked inline.
cflags_game_gcax = [
    *cflags_game,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-inline noauto,deferred",
]

# Chao::CSD UI library (game C++ without RTTI): small data off (globals in .bss, constants in
# .rodata), read-only strings (literals in .rodata), size-optimized with stmw/lmw, deferred inlining
# (functions in reverse definition order) one level deep (recursive inline functions are expanded
# once).
cflags_csd = [
    *cflags_base,
    *msl_includes,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-inline noauto,deferred,level=1",
    "-sdata 0",
    "-sdata2 0",
]

# Metrowerks library flags (the runtime units include the MSL and runtime headers)
cflags_runtime = [
    *cflags_base,
    "-i src/PowerPC_EABI_Support",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
    "-i include/libc",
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

config.linker_version = "GC/2.7"


# Dolphin SDK flags: Nintendo's prebuilt SDK libraries (GC/1.2.5n, -O4,p, unsigned char, default
# small data). Headers in include/dolphin and include/libc; private SDK headers in src/dolphin.
cflags_sdk = [
    "-nodefaults",
    "-proc gekko",
    "-fp hard",
    "-Cpp_exceptions off",
    "-enum int",
    "-char unsigned",
    "-warn pragmas",
    "-requireprotos",
    '-pragma "cats off"',
    "-O4,p",
    "-inline auto",
    "-I-",
    "-i include",
    "-i include/libc",
    "-i src/dolphin",
    "-D__GEKKO__",
    "-DSDK_REVISION=0",
]
# The GX and OS libraries in this game are the Nov 10 2004 builds (SDK_REVISION 2 in the
# dolsdk2004 decompilation), so the os and gx libraries below are built with cflags_sdk_rev2.
# OSArena.c's OSAllocFromArenaHi is in the os object, but the game never calls it and the
# linker drops it. The other SDK libraries with version strings are the Apr 2004 builds
# (Apr 5, VI Apr 7), which revision 0 corresponds to: its OS build string is Apr 5 2004
# 04:13:58, from the same build run.
# Revision 1 is the May 21 2004 patch.
cflags_sdk_rev2 = [flag for flag in cflags_sdk if flag != "-DSDK_REVISION=0"] + ["-DSDK_REVISION=2"]


# CodeWarrior runtime and MSL C library (PowerPC_EABI_Support) as built for this game with GC/2.7:
# signed char, 4-byte function alignment, MSL inlines and deferred inlining.
cflags_eabi = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-common off",
    "-char signed",
    "-func_align 4",
    "-DMSL_USE_INLINES=1",
    "-inline deferred,auto",
    "-i src/PowerPC_EABI_Support",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
    "-i src/PowerPC_EABI_Support/MetroTRK",
    "-D__GEKKO__",
]


# Helper function for Dolphin libraries
def DolphinLib(
    lib_name: str, objects: List[Object], cflags: List[str] = cflags_sdk
) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags,
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "objects": objects,
    }


Matching = True  # Object matches and should be linked
NonMatching = False  # Object does not match and should not be linked
Equivalent = (
    config.non_matching
)  # Object should be linked when configured with --non-matching


config.warn_missing_config = True
config.warn_missing_source = False
config.libs = [
    {
        # MetroTRK debugger stub (TRK_MINNOW_DOLPHIN), built without small data or string pooling
        "lib": "MetroTRK",
        "mw_version": config.linker_version,
        "cflags": [*cflags_runtime, "-str reuse,nopool,readonly", "-inline deferred", "-sdata 0", "-sdata2 0"],
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/mainloop.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/nubevent.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/nubinit.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/msg.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/msgbuf.c"),
            # Matching workaround: the library is built with -sdata 0, but the original serpoll
            # keeps its 4-byte gTRKInputPendingPtr pointer in .sbss; at -sdata 0 it lands in
            # .bss. Revisit when the original per-unit small-data threshold is known.
            Object(
                Matching,
                "PowerPC_EABI_Support/MetroTRK/serpoll.c",
                extra_cflags=["-sdata 8"],
            ),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/usr_put.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/dispatch.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/msghndlr.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/support.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/mutex_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/notify.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/flush_cache.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/mem_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/targimpl.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/mpc_7xx_603e.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/dolphin_trk.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/main_TRK.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/dolphin_trk_glue.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/targcont.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/target_options.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/mslsupp.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/UDP_Stubs.c"),
            # Matching workaround: as serpoll.c above (the original keeps the 4-byte
            # gIsInitialized in .sbss; at -sdata 0 it is addressed through .bss with lis/addi
            # and the code differs).
            Object(
                Matching,
                "PowerPC_EABI_Support/MetroTRK/ddh/main.c",
                extra_cflags=["-sdata 8"],
            ),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/CircleBuffer.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/MWTrace.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/MWCriticalSection_gc.cpp"),
        ],
    },
    {
        "lib": "Runtime.PPCEABI.H",
        "mw_version": config.linker_version,
        "cflags": cflags_runtime,
        "objects": [
            Object(
                NonMatching,
                "Runtime.PPCEABI.H/register_fragment.c",
                # The target unit owns an EABI extab/extabindex record.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Runtime.PPCEABI.H/bad_exception.c"),
            Object(
                Matching,
                "Runtime.PPCEABI.H/bad_exception_dtor.c",
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Runtime.PPCEABI.H/GCN_Mem_Alloc.c"),
            Object(Matching, "Runtime.PPCEABI.H/calloc.c"),
            Object(NonMatching, "Runtime.PPCEABI.H/allocator_core.c"),
            Object(Matching, "Runtime.PPCEABI.H/allocator_release.c"),
            Object(Matching, "Runtime.PPCEABI.H/abort_exit.c"),
            Object(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            # All four operators match; pooled what() strings and weak destructor unwind records differ.
            Object(
                NonMatching,
                "Runtime.PPCEABI.H/fn_803A0208.cpp",
                cflags=cflags_eabi,
                # The native operators retain throw/specification unwind records.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Runtime.PPCEABI.H/__init_cpp_exceptions.cpp"),
        ],
    },
    {
        "lib": "Game",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "objects": (
            [
                Object(NonMatching, "Game/fn_8043BD80.c", cflags=cflags_game_gcax),
                Object(NonMatching, "rw/fn_80443A74.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_804448B8.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80445CF4.c", cflags=cflags_game),
                # Two functions differ. The hierarchy create function fn_804472AC: 7 of its 91
                # words, and it saves r26-r31 (its two relocations name _savegpr_26/_restgpr_26
                # instead of _savegpr_27/_restgpr_27) because maxInterpKeyFrameSize and the new
                # hierarchy get separate registers where the original shares r31. The hierarchy
                # attach function fn_804474D8: 5 of its 41 words (the original copies the node
                # index's zero into the node offset and keeps the index in r31).
                Object(NonMatching, "rw/fn_80446A04.c", cflags=cflags_game),
                # Matching workaround: -inline noauto; see the comment on rw/fn_80440410.c.
                Object(NonMatching, "rw/fn_8044BAB4.c", cflags=[*cflags_game, "-inline noauto"]),
                # NonMatching, USA raw differing words per function (branch displacements included;
                # data unchanged): fn_8044CDC4, fn_8044CEE0, fn_8044CF68, fn_8044D554, fn_8044D6E8,
                # fn_8044D924 and fn_8044DC4C exact. fn_8044DA3C 3: the lis of the skin globals'
                # address is scheduled before the copy of the object pointer and takes r5 instead of
                # r3. fn_8044DD1C 11: the original adds the run's offset to the run table before the
                # first run's (ours adds the two offsets first), and the run counter and the first
                # run's offset take r24 and r25 the other way round. fn_8044DE74 35: the same
                # address order and register colouring in its two inlined copies of fn_8044DD1C, and
                # the matrix index and the normals flag of the rigid-skin loop take r17 and r18 the
                # other way round. fn_8044E408 23: register colouring of the weight offset and shift
                # counters, of two bit-mask temporaries and of the index loop, and two loop offsets
                # start as a copy of the zeroed counter instead of li 0 (which also moves the
                # zeroing of the weight total). fn_8044D344 111 (508 of 528 bytes): in the loop over
                # the bones without hierarchy matrices the original keeps a separate incremented
                # pointer for each of the three boneIds[i] reads and loads the 0 for
                # boneMatrix.flags in every iteration; ours shares one pointer and keeps the 0 in a
                # register.
                Object(NonMatching, "rw/fn_8044CDC4.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8044E6BC.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80451F48.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80453018.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80453980.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8045B6F0.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8045CA38.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8046335C.c", cflags=cflags_game),
                # fn_804649C0 and the data match. fn_80464814 differs in 28 of 107 instruction
                # words, all register numbers (opcodes, relocations and stack offsets are the
                # original's): the two component sizes, start and end take r29/r31/r30 instead
                # of r31/r30/r29, and r5-r8 are permuted among short-lived values (the two GQR6
                # settings, the morph target array, the position type and two table addresses).
                Object(NonMatching, "rw/fn_80464814.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80464A94.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80465CDC.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80466B58.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8046B110.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8046D8C8.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8046EE8C.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80470AC4.c", cflags=cflags_game),
                # fn_80474C7C expands its own recursive call one level deeper than the original (5
                # copies of the body against 4): it is 0x294 bytes against 0x224, with 21 words
                # differing by position over the original's length and 28 unpaired. fn_80475260
                # differs in 7 of its 139 words, in register numbers only: the two differences and
                # the zero of the closing test take other float registers, with the same loads,
                # offsets and operand order. fn_804754F4 is 0x3E0 bytes against the original 0x3D4
                # (110 words differ by position and 3 are unpaired; aligned, 55 pairs differ, 14
                # words are only in the original and 17 only in the build): the flatness test has
                # the original's operations in the original's order with other float register
                # numbers (31 words), and the halving loads bezier[0].y and bezier[1] again where
                # the original keeps the flatness test's loads in registers (19 float loads from
                # bezier against 16), which also changes the order of its arithmetic. fn_80476830
                # also expands its own recursive call deeper than the original: it is 0x210 bytes
                # against 0x1DC, with 26 words differing by position and 13 unpaired. The other 12
                # functions are identical. The compiled .sdata2 is writable (WA) where the
                # original's is allocatable only (A).
                Object(NonMatching, "rw/fn_80474BEC.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80476ABC.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80477344.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8047832C.c", cflags=cflags_game),
                # The line reader (fn_8047A518) is 79 words against the original's 78 (316 bytes
                # instead of 312). Counting differing words at the same position (and, in
                # parentheses, rows that differ once the instruction streams are aligned): 76 of 78
                # (18), because the extra word at 0x08 shifts every later word. maxLen is copied to
                # r7 because the buffer argument move is scheduled before maxLen - 1, and buffer and
                # file take r31 and r29 where the original has r29 and r31.
                Object(NonMatching, "rw/fn_80479A50.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8047A7C8.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8047B720.c", cflags=cflags_game),
                # The orthonormalizer (fn_8047E298) retains 21 register-word differences: the
                # floating-point registers of the axis dot products that pick the pivot pair.
                Object(NonMatching, "rw/fn_8047E100.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_8048222C.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80482BC4.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_804842C8.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_80487914.c", cflags=cflags_game),
                # USA raw differing words: fn_8048A178 16 (eight first-block instructions in
                # another order: lis, the y shift, a store, two lfd, the compare, fsubs and fmuls;
                # registers and operands identical), fn_8048A790 40 (non-volatile register
                # assignment r20-r31 only; its inlined copies in fn_8048A96C match).
                Object(NonMatching, "rw/fn_8048A178.c", cflags=cflags_game),
                Object(Matching, "rw/fn_8048D85C.c", cflags=cflags_game),
                # fn_80496408 differs in 7 words: its error strings are addressed from a .data
                # base 0x74 bytes below the original's. The original loads 0x8056E4F8 (fn_80495428's
                # jump table, 0x74 bytes after fn_804951B8's at 0x8056E484) as its base. That suggests
                # the original file's .data starts there and fn_804951B8 belonged to another file
                # (inferred, not established).
                Object(NonMatching, "rw/fn_804951B8.c", cflags=cflags_game),
                # fn_8049D934 differs in 10 words: in the duplicate check of the clusters of interest
                # the index, its 12-byte offset and the hoisted count take r7/r5/r6 instead of
                # r5/r6/r7. All other functions and the data match.
                Object(NonMatching, "rw/fn_8049D408.c", cflags=cflags_game),
                # Matching workaround: -inline noauto; at the default setting .text is 0x1738 bytes,
                # with the flag 0x1710 like the original's. Revisit when the unit's real inline
                # settings are found.
                Object(NonMatching, "rw/fn_804A55CC.c", cflags=[*cflags_game, "-inline noauto"]),
                Object(NonMatching, "rw/fn_804A6CDC.c", cflags=cflags_game),
                Object(NonMatching, "rw/fn_804A90F8.c", cflags=cflags_game),
                # All 35 functions have identical instructions. The unit's own data and its order
                # are the original's; the accessor of the switch counter is emitted after the
                # template instances that follow ApplyState here, directly after ApplyState in the
                # original.
                Object(NonMatching, "Game/CandleStick.cpp", cflags=cflags_game_cpp),
                Object(Matching, "Game/CircusBall.cpp", cflags=cflags_game_cpp),
                # 23 of 29 functions are identical in every word and relocation (target and section
                # offset). The other six differ only in where data sits in the unit's sections. The
                # original's .rodata starts with 0x1C unreferenced zero bytes, in front of the three
                # axes of FrameRotationAxes.h and the TNumEdit names, which this build does not
                # reproduce, so the axes and the strings sit 0x1C lower in .rodata: 3 immediate
                # words differ in 0x801307D8 and 6 in the constructor, and relocation offsets in the
                # destructor and the allocator's allocate. The TNumEdit and CharaColliBase type
                # records that the headers add put 0x30 bytes in front of .data and .sdata, which
                # moves relocation offsets in the constructor, the destructor and the functor
                # manager. The registry accessor's guard byte is the second byte of .sbss in the
                # original and follows the pointer here (two relocation offsets). The original's
                # .rodata ends with the string "string constructor: n > max_size\n", which this
                # object does not have. This object has a 32-byte local copy of std::swap (called by
                # the weak boost::function1 swap) and the sp_counted_base vtable and RTTI, which the
                # original unit does not have.
                Object(NonMatching, "Game/CircusPole.cpp", cflags=cflags_game_cpp),
                # All 85 functions have identical instructions. The RTTI and vtable records differ
                # in layout, and the object has additional weak template instances.
                Object(NonMatching, "Game/Coaster.cpp", cflags=cflags_game_cpp),
                # Every function is instruction-identical, and the functions are in the original's
                # order. ThreatObj's destructor is a global symbol here (a plain out-of-class
                # definition under auto_inline) where the original's is weak. The object also has a
                # 32-byte local copy of std::swap<any_pointer> (called by the weak boost::function1
                # swap) that the original unit does not have. The data matches except for records
                # the original unit does not have: the std::exception type record in .sdata and its
                # two name strings in .rodata come before those of checked_deleter<ThreatObj>
                # (moving them 8 and 0x1C bytes later), and the std::exception and sp_counted_base
                # vtables are appended to .data.
                Object(NonMatching, "Game/ThreatObjHolder.cpp", cflags=cflags_game_cpp),
                # All 14 functions have identical instructions; .data, .rodata and .sdata match and
                # .sdata2 is 4 bytes short of the original's trailing pad. GetTaskGroup is the
                # header's inline accessor, emitted here as a weak copy with its guard and task
                # group statics, but the unit has no .sbss and .bss ranges for those statics (USA
                # 0x805EE7B8 and 0x8057D828-0x8057D840 in the original) yet.
                Object(NonMatching, "Game/RainEffect.cpp", cflags=cflags_game_cpp),
                # Every function, the data and all relocations match except ProcessHits, which is
                # one word short: the original branches twice on one comparison of the word at 0x50
                # of the character info (the second branch skips the cast check), and the single
                # natural test compiles to one branch fewer.
                Object(NonMatching, "Game/TornadoCollision.cpp", cflags=cflags_game_cpp),
                # All 78 functions have identical instructions (some refer to symbols that keep
                # placeholder names). checked_delete<CityLaser> is a local symbol here where the
                # original's is weak. 63 of the 78 functions are in the original's relative order:
                # among others, the vector implementation's clear (0x800E2404) is emitted after
                # the vector's clear here, and remove_copy_if (0x800E24E4) after find_if. Raw
                # section sizes as emitted, with the weak copies that the link discards (the
                # original's in brackets): .text 0x30A8 (0x2000), .rodata 0x1B2 (0x168), .data
                # 0x188 (0x128), .sdata 0x4C (0x38), .sbss 0x11 (0x18) and .sdata2 0x38 (0x38;
                # writable here, read-only in the original). The unit is split in USA (GUPE8P)
                # only. Normal builds link the original object.
                Object(NonMatching, "Game/CityLaserHolder.cpp", cflags=cflags_game_cpp),
                # All 11 functions have identical instructions, and the whole object matches once
                # the 14 weak and local copies the linker discards are set aside, except the order
                # of the nine floats in .sdata2 (0x18-0x38): the original pools 70.0f, 1.0f, 0.1f,
                # 0.6f, 0.0f, 0.3f, 0.7f, 1.2f, 1.5f; this build pools 0.3f, 0.7f, 1.2f, 1.0f,
                # 1.5f, 0.0f, 0.1f, 0.6f, 70.0f (UpdateRotation's order of first use), so the
                # .sdata2 relocations of the functions point at other offsets.
                Object(NonMatching, "Game/ElecCube.cpp", cflags=cflags_game_cpp),
                Object(NonMatching, "Game/GrindGadget.cpp", cflags=cflags_game_cpp),
                Object(Matching, "Game/PopFooting.cpp", cflags=cflags_game_cpp),
                # All 33 functions have identical words. The data sections are not compared: the
                # compiled object's .data and .sbss are 0x104 and 0x2D bytes against the original's
                # 0xC0 and 0x10.
                Object(NonMatching, "Game/GravityChangeZone.cpp", cflags=cflags_game_cpp),
                # The remaining differences: five allocations pass lower __LINE__ values (one word
                # each; the original passes 723, 965, 667, 773 and 1046); CopyFirstComponent
                # computes the length of the component once where the original subtracts the
                # pointers twice (five words); ResetEntry reaches its five float literals through
                # one pooled .rodata base where the original addresses each literal with its own
                # lis (33 words, shorter by seven; the pooled base is the only remaining
                # difference).
                Object(NonMatching, "Game/CSD/csdAccess.cpp", cflags=cflags_csd),
                # The range 0x8035C5CC-0x8035F81C is the one gap between csdAccess and csdMatrix;
                # its .rodata holds the file name string "csdLoader.cpp", which only
                # ExtractFileParts uses (the __FILE__ of its allocations), so the other functions
                # are in this unit because they share its address range. All 53 of its functions are
                # sourced (the RCPtr<CTexList> members from 0x8035EC38 are template instances). The
                # RenderState functions, ResolveProject, LoadProject, the Normalize* functions,
                # FindSceneNameIndex, ApplyScreenAspect, DrawScene, DrawLayer, DrawElement,
                # UnpackPatternBlend, PackPatternBlend, SplitFloat, SetEntryColors, TintEntryColors,
                # HoldKeyValue, InterpolateLinear, InterpolateColor, TransformPoint, UpdatePalette,
                # UpdateEntries, UpdateEntry, EvaluateChannels, UpdateEntryTransform, RCPtr::Reset
                # and the constructor of its holder match (rodata operands and the holder's vtable
                # compared by target). SwapBytes differs by the register of the loaded value in four
                # instructions. InterpolateKeys differs in that the original saves its first
                # argument to pass it again in the default case. InterpolateHermite differs in
                # instruction order, registers and one extra address instruction in the original.
                # ExtractFileParts has the original's 102 words and differs in 13: the original
                # loads the file's first word after copying the six arguments to saved registers,
                # where this build loads it after the first copy and interleaves the rest with the
                # comparison (eight words), and the five allocation __LINE__ values (471, 480, 494,
                # 504 and 512 in the original). DrawQuadElement has the original's 111 words and
                # differs in 11 (the filter value and the value passed to SetField0x24 have each
                # other's saved registers, and one load is placed differently). DrawTextElement (152
                # words, the original's 165) copies the corners of a glyph without texture with a
                # different address computation (the original multiplies the vertex index by the
                # vertex size for the x and y of corners 1 to 3), plus register and scheduling
                # differences. EvaluateTrack (168 words, the original's 187) calls PackPatternBlend
                # in case 6 where the original expands it in place (and first copies the
                # interpolated value to a second stack slot); outside case 6 it differs only in
                # branch displacements, stack frame offsets (the original's frame is 16 bytes
                # larger) and the register of one comparison operand. Counting differing words at
                # the same position (and, in parentheses, the original's words outside the runs that
                # still match once the instruction streams are aligned): SetEntryPattern (317 words,
                # the original's 319) differs in 201 (105): the original copies the vertices that
                # change layout word by word through integer registers and addresses some stores
                # differently. The DeleteRelease RCPtr::Assign has the original 120-word size and
                # differs only in the holder allocation line: 156 in csdRCObject.h versus native
                # 410. Reset and the holder's constructor come after RenderState::End, as in the
                # original; the out-of-line CMemoryAlloc::AllocObject that the holder allocation
                # emits after them is a weak copy of a function the game has at 0x8003DF84.
                # Additional weak copies include the CTexList holder and CFunctorBase destructors,
                # the functor vtable, default RCPtr constructor, no-policy Assign, holder
                # constructor, and RCPtr<CTexList> operator= (0x30) and counted-reference Assign
                # (0x1AC). Source .data is 28 bytes; the original has none. Normal links use the
                # original object.
                Object(NonMatching, "Game/CSD/csdLoader.cpp", cflags=cflags_csd),
                # Matching workaround: -inline auto for this unit only (the rest of the library uses
                # -inline noauto). The texture array's constructor (0xA0 bytes) and destructor (0x54
                # bytes) are emitted out of line and also expanded in CTexListRW::Load and in the
                # destructor of CTexListRW, as in the original; under -inline noauto a function is
                # expanded only when it is declared inline, and then no out-of-line copy is emitted.
                # Revisit if the original's flags or an inline declaration that reproduces this are
                # found.
                #
                # The RenderWare implementations of the library's file system, drawing, allocator
                # and texture list, and the function that installs them (the file name is the one
                # its allocation calls pass). 39 of its 45 functions match in raw instruction words.
                # DrawPrimitive2D (49 words) differs in 10: the registers of the source vertex
                # pointer and the colour word are swapped. The draw without texture coordinates (52
                # words) differs in 27: the original copies the vertex count to r5 before the loop,
                # where this build copies it after the loop, so the loop uses other registers.
                # CTexListRW::Load (79 words) differs in 8: the registers of the dictionary and of
                # the array's first element are swapped, and the allocation passes line 141 of this
                # file where the original passes 70. The texture array's destructor matches; its
                # constructor differs only in passing line 141 for line 70. InitLibraryRW (139
                # words) differs in 25 only by the .bss offsets of its function-local statics: the
                # original has 12 more bytes before the first record. The holder's Assign (at
                # 0x8036342C, 120 words) differs only in its holder allocation line, 156 versus
                # native 410 in csdRCObject.h. Weak copies of the allocator's default slots and of
                # the CTexList, CMemoryAlloc and RCObject vtables are also emitted here. .data
                # differs as well: the vtables come out in a different order from the original's.
                # .rodata differs too (0x9D bytes, the original's 0xA8): the
                # original aligns the assertion text and the empty string to 8 bytes. Matching
                # workaround: -inline auto,deferred,level=1 here, while the rest of Chao::CSD uses
                # -inline noauto. The original expands the TexArray constructor and destructor in
                # CTexListRW::Load and ~CTexListRW and also keeps their out-of-line copies; -inline
                # noauto cannot produce both. Revisit if the original's flags or an inline
                # declaration that reproduces both are found. Further weak copies include the
                # CTexList and byte holder/CFunctorBase destructors, their tables, and the byte
                # pointer's default constructor, no-policy Assign and holder constructor. Source
                # .data is 664 bytes versus 544 native bytes. Normal links use the original object;
                # the extra copies are not selected by those links.
                Object(
                    NonMatching,
                    "Game/CSD/csdTexListRW.cpp",
                    cflags=[*cflags_csd, "-inline auto,deferred,level=1"],
                ),
                # The texture list over an existing RenderWare texture dictionary (file name
                # unknown). 6 of its 7 functions match in raw instruction words; the holder's Assign
                # (120 words) differs only in allocation line 156 versus native 410. The constructor
                # and destructor of the texture array are called out of line, as in the original.
                # The constructors of CTexListRW2, CTexListRW and CTexList and the allocator's
                # AllocObject and FreeObject are also emitted as weak copies, as are the CTexList
                # and RCObject vtables. The byte pointer's default constructor, no-policy Assign and
                # holder constructor are also emitted, along with byte and CTexList
                # holder/CFunctorBase destructors and tables. Source .data is 128 bytes versus 40
                # native bytes. Normal links use the original object.
                Object(NonMatching, "Game/CSD/fn_80364058.cpp", cflags=cflags_csd),
                # The accessors that override the animated values of an element's entry
                # (CMotionPattern), its constructor and Copy, and UpdateTransform. 32 of 32
                # functions are sourced. 15 have identical instructions; 13 differ only in the
                # __LINE__ passed by their allocations (one word each, two in UpdateTransform; the
                # original's lines run from 54 to 1067 in a file far longer than this one). The
                # holder Assign for the free and function release policies has the original
                # 115-word size and differs only in allocation line 156 versus native 410.
                # GetTranslation and GetScale (49 words, the original's 45) copy their result
                # through the float registers where the original uses the integer ones. The .rodata
                # holds the same four strings in a different order (the original has the holder's
                # error text first). The unit also emits weak copies of the CMotionPattern
                # destructor (identical to the game's copy, which comes from csdmScene.cpp),
                # RCObject<unsigned char>::SetRelease, CMemoryAlloc::AllocObject and
                # CMemoryAlloc::FreeObject and of
                # the RCObject vtables for unsigned char and MatrixValue. Its .bss holds the free
                # release policy as one byte, where the game's symbol spans the 8 bytes up to the
                # next one. The MatrixValue pointer's default constructor, no-policy Assign and
                # holder constructor are also weak copies, as are the byte and MatrixValue
                # holder/CFunctorBase destructors and tables. Source .data is 72 bytes versus 16
                # native bytes. Normal links use the original object; the extra copies are not
                # selected by those links.
                Object(NonMatching, "Game/CSD/csdmMotionPattern.cpp", cflags=cflags_csd),
                # The units below that use -Cpp_exceptions on are those whose original object
                # carries extab/extabindex entries (C++ exception tables); the default is off.
                # 3x4 matrix helpers. Three of 28 functions still differ (raw differing instruction
                # words, by position, or the larger length minus the exact LCS where the sizes
                # differ). The look-at matrix (fn_8040B33C; 2 words) swaps one fneg with the next
                # lfs. The inverses (fn_8040BCD4, 140 words; fn_8040BEF8, 145 words) differ in
                # scheduling, registers and saved registers: fn_8040BEF8 has the target's arithmetic
                # opcodes and saves 1 more FPR (152 instructions instead of 148) and rounds
                # different terms before the fused additions of the translation (USA 0x8040BFEC,
                # 0x8040C01C), so element [0][3] can differ in the last bit; fn_8040BCD4 reuses the
                # determinant's products m10 * m22 and m12 * m20 for element [1][0], which the
                # target computes again (2 fsubs and 1 fneg where the target has 1 fmsubs and 1
                # fnmsubs), and saves 2 more FPRs (146 instructions instead of 137).
                # Matching workaround: -inline auto added to the game flags for this unit (the
                # library code at 0x80410630 below also uses automatic inlining). The original has
                # an out-of-line copy of the matrix's copy constructor directly after fn_8040BAC4
                # (0x8040BCB4, with fn_8040C148's loop expanded in it; fn_8040BAC4 and fn_8040BEF8
                # call it) and calls an out-of-line assignment (0x80325384) in fn_8040B6F8. Without
                # the flag all three sites compile to fn_8040C148 calls; with it fn_8040C148 is
                # expandable, the two members that call it stay calls, and the build calls them at
                # those sites. The unit also emits a weak copy of the assignment (with the loop
                # expanded) that the original does not have in this range. Revisit if the flags of
                # this part of the library are recovered.
                Object(
                    NonMatching,
                    "Game/fn_8040B034.cpp",
                    cflags=cflags_game_cpp,
                    extra_cflags=["-Cpp_exceptions on", "-inline auto"],
                ),
                # The library code at 0x80410630-0x8042166C is built with one flag set (-O4,s,
                # -use_lmw_stmw on, -str reuse,readonly, -inline auto,level=1), taken as the
                # library's own build settings rather than per-unit workarounds. Game/fn_80410630.c,
                # Game/fn_8041116C.cpp, Game/fn_80411714.c, Game/fn_80413B30.c,
                # Game/fn_804157E8.cpp, Game/fn_8041583C.c, Game/fn_80415854.cpp and the later
                # NonMatching pieces of the control of motions (Game/fn_80416198.cpp,
                # fn_8041FD70.cpp, fn_8041FF0C.cpp, fn_80420308.cpp and fn_8042043C.cpp) and the
                # later units from Game/fn_80420724.cpp to Game/fn_804211CC.c carry it.
                # Game/fn_804110EC.c, Game/fn_804202B8.c and the empty functions Game/fn_8041FD6C.c,
                # Game/fn_8041FF08.c and Game/fn_80420438.c omit it: their objects are identical
                # with or without it.
                # Groups of numbered resources. Not complete (differing words, GUPE8P; for the two
                # functions of different length, original words left unmatched by
                # difflib.SequenceMatcher(autojunk=False) over the instruction words):
                # fn_804124DC 12 of 70 (r5 and r6 swapped in the inlined item lookup); fn_80413058 7
                # of 122 (r5 and r6 swapped in the overlap loop, and li r30,0 where the original
                # copies mr r30,r29 before the last loop); fn_80413318 0x21C bytes instead of 0x220,
                # 74 of 136 words differ: the original branches to an else block (li) for a zero
                # records offset where this build sets 0 first, it schedules one subf before two
                # register copies where this build has it after them, and it allocates the saved
                # registers differently; fn_80413538 0x478 bytes instead of 0x47C, 94 of 287
                # words differ: the original computes the name bytes of a group that owns itself in
                # r0 and copies them (mr r31,r0), and gives the saved registers in another order.
                # The .bss objects come out in first-use order; the original has nameBuffer first,
                # the definition order a C++ compile keeps, and fn_804124DC's initialisation test is
                # the code MWCC gives the guard of a C++ function-local static.
                Object(
                    NonMatching,
                    "Game/fn_80411714.c",
                    extra_cflags=[
                        "-Cpp_exceptions on",
                        "-O4,s",
                        "-use_lmw_stmw on",
                        "-str reuse,readonly",
                        "-inline auto,level=1",
                    ],
                ),
                # Reading of animation curves. The flags follow the library code (fn_80410630.c,
                # where the inline depth is shown); with level=1 the key reader must be a macro.
                # Not complete: fn_80415530 is 0x10C bytes instead of 0x11C and 62 of its 71 words
                # differ (original words left unmatched by difflib.SequenceMatcher(autojunk=False)
                # over the instruction words): the original also saves f28 (4 more words) and uses
                # other float registers and frame offsets. The other 15 functions match.
                Object(
                    NonMatching,
                    "Game/fn_80413B30.c",
                    extra_cflags=[
                        "-Cpp_exceptions on",
                        "-O4,s",
                        "-use_lmw_stmw on",
                        "-str reuse,readonly",
                        "-inline auto,level=1",
                    ],
                ),
                # Quaternion helpers that follow the control of motions in the same library. All
                # three functions are identical to the original, but the pool of float literals
                # (.sdata2 0x805FAE30-0x805FAE48) is in another order: the original's is 0, 2, 1,
                # 0.9999, 0.5, 4 and ours is 1, 0, 0.9999, 0.5, 4, 2 (the order of first use), so
                # the literals are addressed at other offsets. The original pools 0 and 2 before
                # fn_80420724's literals, although 2 is first used in fn_804208EC: a throwaway
                # function storing 0.0f and then 2.0f placed first reproduces the original order,
                # so the pool was most likely started by code the executable does not contain.
                # Matching needs that code's real form. Built with the MSL headers for <cmath>.
                Object(
                    NonMatching,
                    "Game/fn_80420724.cpp",
                    cflags=[*cflags_base, *msl_includes],
                    extra_cflags=[
                        "-Cpp_exceptions on",
                        "-O4,s",
                        "-use_lmw_stmw on",
                        "-str reuse,readonly",
                        "-inline auto,level=1",
                    ],
                ),
                # Support code of the same library after the quaternion helpers: the byte reversal
                # (two functions that do not match yet). The start-up and shut-down wrappers with a
                # name registry before it (Game/fn_80420C30.c) and the ARAM transfers and allocator
                # after it (Game/fn_804211CC.c) are in the all-region list below.
                # Not matching: fn_8042118C (4 of 16 words differ): the two byte loads of each pair
                # get each other's registers (a register swap). fn_804210E4
                # (32 of 42 words differ; 35 words against 42) tests the address of each of its two
                # 16-bit halves twice before reversing the bytes, and the original hoists only the
                # second address out of the loop; no single-level inline form tried (a null test
                # inside the inline function, around the call, or both) produces the double test.
                Object(
                    NonMatching,
                    "Game/fn_804210E4.c",
                    extra_cflags=[
                        "-Cpp_exceptions on",
                        "-O4,s",
                        "-use_lmw_stmw on",
                        "-str reuse,readonly",
                        "-inline auto,level=1",
                    ],
                ),
            ]
            if config.version == "GUPE8P"
            else []
        ) + [
            # These units are enabled for all regions; the conditional list above remains USA-only.
            # The one and zero literals remain local copies of the unowned shared original pool.
            Object(NonMatching, "Game/fn_8040C908.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8040C924.cpp", cflags=cflags_game_cpp),
            # The one, zero and threshold literals remain local copies of the shared original pool.
            Object(
                NonMatching,
                "Game/fn_8040C958.cpp",
                cflags=cflags_game_cpp,
                # The original retains eight-byte extab and twelve-byte extabindex records.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/fn_8040CA10.cpp", cflags=cflags_game_cpp),
            # The 0.0001f pool is shared with fn_8000ABA8/fn_8000AD08 in the original larger unit.
            Object(NonMatching, "Game/fn_8000B044.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80015B60.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/fn_8040D0AC.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                NonMatching,
                "Game/fn_8040C874.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/fn_8040D1B4.cpp",
                cflags=cflags_game,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # The next two functions have identical instructions; each reads a float outside
            # its split that other functions also read (0x805F1AF8; 0x805F18E8), where these
            # one-function units keep local copies. fn_8003B9E8 also emits weak std::sin,
            # std::cos and sqrtf constant copies, which the linker discards.
            Object(NonMatching, "Game/fn_8003B9E8.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_8001E070.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8040CBF8.cpp"),
            Object(Matching, "Game/fn_8040CA84.c", cflags=cflags_game),
            Object(
                Matching,
                "Game/fn_8040C340.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/fn_8040C3AC.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/fn_8040CAB4.cpp"),
            Object(Matching, "Game/fn_8040C244.c"),
            Object(Matching, "Game/PlayerBehaviorDamage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorDarkSpin.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8001C4B8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80021C04.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80020A20.cpp", cflags=cflags_game_cpp),
            # Both original units own C++ exception-table records.
            Object(
                Matching,
                "Game/fn_8040C25C.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # Matching workaround: extab_padding writes the original's two padding bytes of the
            # constructor's exception action record (extab+0x16, ac 02 in all three regions). MWCC
            # fills that padding with leftover stack contents, so no compiler host reproduces it;
            # the code and the meaningful exception data match.
            Object(
                Matching,
                "Game/fn_8040C2B8.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
                extab_padding=b"\xac\x02",
            ),
            # 45 of its 46 functions match individually. LoadFile (57 words, 228 bytes) differs
            # in one allocation immediate: it passes line 47 instead of 137. The map helpers emit
            # in a different order, and an extra weak
            # CMemoryAlloc::FreeObject copy is emitted without a reference from this unit.
            # Weak byte-holder and CFunctorBase destructors and their 12-byte and 16-byte tables
            # are also emitted. They shift the CTexList table: source .data is 66 bytes versus
            # 40 native bytes, and the object comparison's matched-data count is 8 bytes rather
            # than 48. Normal links use the original object.
            Object(NonMatching, "Game/CSD/csdTexList.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdMatrix.cpp", cflags=cflags_csd),
            Object(Matching, "Game/ResourceOneFile.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80014D58.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80014EC0.cpp", cflags=cflags_game_cpp),
            # The fn_8040CB58 member owns the original extab/extabindex records.
            Object(
                Matching, "Game/fn_8040CB2C.cpp", extra_cflags=["-Cpp_exceptions on"]
            ),

            # The zero-tolerance literal still belongs to the shared original pool.
            # The 0.0001f literal lies four bytes past an 8-byte boundary in the shared .sdata2 pool
            # (USA 0x805F1714; Japan 0x805F1D34; PAL 0x805F27B4); a separate 8-aligned pool
            # cannot start there.
            Object(NonMatching, "Game/fn_8000A950.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8000A980.cpp", cflags=cflags_game_cpp),

            # Tail of a larger original file whose functions own the pool at 0x805FAD50:
            # 1.0f, 0.0f, 0.99999f, 0.5f and 1e-5f are used by fn_8040C3EC, fn_8040C55C,
            # fn_8040C874, fn_8040C908 and fn_8040C958. fn_8040CB58 uses the next pool at
            # 0x805FAD68. External literal symbols would hide this artificial unit boundary;
            # revisit when the data-owning functions can be sourced and merged into this unit.
            Object(NonMatching, "Game/fn_8040CAF8.cpp"),
            Object(Matching, "Game/fn_8040E310.c"),
            Object(Matching, "Game/fn_8040E38C.c"),
            # The code matches; the literals continue the preceding functions' pool.
            # This one-function unit's 8-aligned pool cannot begin at 0x805F1984 (4 mod 8):
            # the object's .sdata2 is 0x8 writable bytes against the original's 0xC read-only ones.
            Object(NonMatching, "Game/fn_80027D5C.cpp", cflags=cflags_game_cpp),
            # The palette object of a scene (CMotionPalette, which owns the palette block
            # through a reference-counted handle) and the CMotionPattern constructor that wraps
            # one of its entries. 12 of 12 functions are sourced; 8 match in raw instruction
            # words. Source read-only data is 70 bytes against the original 72-byte extent.
            # The CMotionPalette constructor and Rebuild differ in one word each, the __LINE__
            # of their allocations (the original passes 55 and 100). The holder Assign for the
            # function release policy has the original 115-word size and differs only in
            # allocation line 156 versus native 410. GetPattern retains seven positional setup/load
            # scheduling differences, including an equivalent palette-pointer base register.
            # The holder's SetRelease matches but comes last in the unit, where the original
            # has it right after the holder constructor for the function policy (see csdRCObject.h).
            # The source also emits weak copies of RCPtr<unsigned char>::Reset, the holder
            # constructor for the delete policy and CMemoryAlloc::AllocObject, plus a local
            # delete-policy Assign referenced only by that source Reset. It also emits a weak
            # RCObject<unsigned char> vtable (the original unit has no .data). Normal links
            # select the original unit and its existing providers; these links do not include
            # this source object or establish which source weak copies would be discarded.
            # Additional weak copies include byte and MatrixValue default constructors,
            # no-policy Assign and holder constructors, plus their holder/CFunctorBase destructors
            # and tables. Source .data is 56 bytes; the original has none.
            Object(NonMatching, "Game/CSD/csdmMotionPalette.cpp", cflags=cflags_csd),
            # All 25 functions and their owned data are represented. 23 of the 25 functions have
            # identical instruction words and relocation targets; BuildTextEntry and InitPalette
            # remain NonMatching. BuildTextEntry is 0x540 bytes versus 0x564, with 316 differing
            # overlapping instruction words and nine unpaired native words. InitPalette is 0x190
            # versus 0x19C, with 99 differing overlapping words and three unpaired native words.
            # The differences include control/register choices, allocation lines and InitPalette's
            # pooled read-only-data addressing. The original allocation lines are 442 and 234.
            # The scoped recursive expansion keeps MarkMatrixUsers in its original position.
            # Read-only data matches all 48 bytes; the three BSS words retain their offsets, with
            # 12 source bytes versus the original 16-byte extent including trailing alignment.
            Object(NonMatching, "Game/CSD/csdMotionPalette.cpp", cflags=cflags_csd),
            # Scene objects, playback, node lookup and non-owning listeners. Of the 195 native
            # bodies, this source emits 167 identified counterparts. The 158 instruction-identical
            # bodies include two tree methods that call the key comparator instead of distinct
            # value_compare wrappers. The source expands those wrappers into their callers; the
            # original keeps separate copies and emits the key comparator after the first wrapper.
            # Five destructor models remain provisional, and five
            # operations are expanded in headers. Remaining helpers are external to this object;
            # five are emitted by Node. Unidentified callback/functor tables keep placeholders.
            # The nested CFunctorBase name comes from the original name pool; its association with
            # the holder's +0x0C pointer and CBase inheritance remain inferred. Matching deleting
            # instructions and table/destructor references alone do not identify fn_80367FB4,
            # fn_80364BE4, fn_80365F28, lbl_8055FE98 or lbl_8055FEA8 in USA (GUPE8P).
            # Nine bodies differ in allocation lines, pooled constants, indexed addressing,
            # iterator accessors, return-object stores or the final repeated motion-index copy.
            # Scene initialization passes allocation line 128 rather than native 173; root-pattern
            # allocations pass 486/473 rather than 1124/1102.
            # Definitions with established native identities follow descending addresses; callback
            # destructor placement is provisional. Among the 167 paired bodies, 130
            # retain native relative order. Generated helpers still differ: map traversal helpers
            # precede the font-handle copy constructor, while callback-list and map/reference
            # destruction helpers follow the scene destructor instead of their earlier native
            # positions. Tree find/insert helper order and the reversed GetSender/destructor
            # adjustment thunks also remain. The MatrixValue default reference constructor and its
            # assignment/holder helpers follow CMotionPattern's copy constructor as in the original.
            # The first 0x58 .data bytes and 0x4C .rodata bytes match with their relocations; this
            # includes the member-pointer constants used by the now-identical frame update.
            # Node lookup emits both 64-byte pair constructors and has the original 372-byte size;
            # its remaining instruction difference is allocation line 420 versus native 974.
            # Source .data is 448 bytes versus 464 native bytes. One unused direct member pointer
            # is unemitted; two native 28-byte zero ranges remain unclassified. The provisional
            # callback-holder table has a four-byte native zero tail. Read-only data is 130 bytes
            # before alignment versus 136 native bytes. The one-byte policy object does not identify
            # the remaining seven native BSS bytes. Extra weak reference/functor copies remain.
            # A source link with Node, without Project, lacks the constructor helpers fn_80364F30
            # and fn_8036528C. Normal links retain the original Scene object in every region.
            Object(NonMatching, "Game/CSD/csdmScene.cpp", cflags=cflags_csd),
            # The complete node source, including its constructor, destructor, callbacks, channel
            # map and owned data. The original translate-X/Y cases read the pair directly; the
            # other 13 call outlined iterator and reference arrows. Ten cases preserve the original
            # calls and operations. Rotation, pattern and the three value cases expand the arrows
            # to six words instead of four, adding eight bytes per case. All 97 native functions
            # are emitted, with 95 identical instruction bodies. In USA (GUPE8P), Japan (GUPJ8P)
            # and PAL (GUPP8P), the switch is 760 bytes versus 720, with 124 differing positional
            # words and 10 extra source words. The five expanded cases and default/epilogue branch
            # displacements remain. The constructor differs in its allocation line (45 versus 51).
            # The callback reference destructor has the original 0x198-byte body. The object also
            # emits a 0x20-byte weak typed-pointer remove copy, whose native definition is in Scene
            # at 0x803655D0 in USA, and a 0x1C-byte weak RCPtr<CNode>::operator-> copy that the
            # original object references externally. Both member pointers, all three vtable groups
            # and the literal contents are represented. The switch-table addends differ, and a
            # weak byte-holder vtable shifts the element-data-reference vtable.
            # Function order also differs: the map destruction group (__destroy, deallocate,
            # __node_alloc, allocator destroy and __alloc) follows the tree destructor, ahead of
            # root(), instead of following fn_8036B9FC. The pair destructor moves into that group
            # from its original position before ClearHidden. The element-data-reference destructor
            # follows root(), rather than the node destructor. Map and callback-list constructors
            # precede Attach/Clear instead of following them. fn_8036B9FC follows Copy instead of
            # the callback compressed-pair constructors. The two adjustment thunks are reversed:
            # GetSender precedes the destructor. Extra weak reference/container copies and their
            # support data are also emitted. A local, non-weak 0x1CC delete-policy Assign is reached
            # only by the weak RCPtr<unsigned char>::Reset. Normal links retain the original object
            # in every region. Weak holder/CFunctorBase destructors and tables are emitted for
            # CNode, MatrixValue, CNodeCallback, unsigned char and UnkNodePayload_80364C40. Byte and
            # payload default constructors, no-policy Assign and holder constructors are also
            # emitted. The source object's .data is 292 bytes versus 152 native bytes, before link
            # selection of weak copies.
            Object(NonMatching, "Game/CSD/csdmNode.cpp", cflags=cflags_csd),
            # Project resources, scene/collection creation, named and ordered indexes, queued
            # changes and listener cleanup. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) each
            # have 169 emitted counterparts for 178 native functions; 151 instruction streams
            # are identical. Nine iterator and comparator operations have no separate
            # emitted copy. Five of the 151 bodies make seven calls to SceneNameCompare where the
            # original calls distinct value_compare wrappers (USA functions 8036E5F4, 8036E6CC,
            # 8036EDA4, 8036F580 and 8036F688). For example, 8036E5F4+0x48 calls native 8036E678;
            # the source expands value_compare and calls the key comparator directly. The
            # original emits its comparator immediately after the first separate wrapper.
            # In 8036D0BC and 8036F4F0, three calls also use local weak const-key pair destructors
            # instead of the original external definitions at 800418A4 and 80041B70 in USA.
            #
            # Differing bodies: USA addresses identify the corresponding functions in all regions.
            # Sizes and positional counts below agree in each region. Different words are counted
            # at equal positions in the overlap; tail words are unpaired by length, not an aligned
            # instruction-edit distance. Allocation lines, inlining and stack/register choices
            # remain. LoadFile combines the original cmplwi and mr into one mr. instruction;
            # in 8036C318 the source loads before two prologue stores instead of after them.
            # In fn_8036C8E0 the source loads the order-change iterator's node pointer once before
            # the loop, into r30, where the original loads it in every pass; the loop's registers
            # differ with it, and the prologue loads the change's node and forms its key's
            # address as its third and fifth instructions, where the original has them eighth and
            # tenth.
            # Definitions follow descending established original addresses. Of the 169 paired
            # bodies, 111 retain original relative order; generated helper order still differs.
            # USA address  Native bytes  Source bytes  Different words  Native tail  Source tail
            # 8036BCAC        312           312               1            0            0
            # 8036BE04        480           480               1            0            0
            # 8036C0C4        388           388               1            0            0
            # 8036C318         84            84               3            0            0
            # 8036C46C        248           248               1            0            0
            # 8036C8E0        412           412              19            0            0
            # 8036D054        104           136              22            0            8
            # 8036D2FC        276           276               1            0            0
            # 8036D448        180           180               1            0            0
            # 8036D598        200           200               1            0            0
            # 8036DD44        212           212               1            0            0
            # 8036DF18        460           460               1            0            0
            # 8036E114        648           644             121            1            0
            # 8036E3A8        176           176               1            0            0
            # 8036E458        308           320              47            0            3
            # 8036ECF0        176           176               1            0            0
            # 8036EE74        176           176               1            0            0
            # 8036F470        128           128               4            0            0
            #
            # The source keeps weak copies of the SceneList-handle destructor, raw Scene-pointer
            # reset, Node-handle, callback-list and scene-node-map constructors, and the begin/end
            # pairs for the removal and order-change lists. The original callback-list and
            # scene-node-map constructors belong to Scene; the other seven definitions are outside
            # these CSD files. For example, original removal processing at 8036C3AC calls external
            # list begin/end at 8003EB64/8003EB28 in USA; this source keeps local weak copies.
            # The Project destructor also calls local weak order-change-list, float-multimap and
            # name-multimap destructors instead of the external definitions at 8003E874, 8003EF90
            # and 8003F0A8 in USA. Each immediate destructor has the original 76-byte instruction
            # shape after masking branch displacements; the different call targets remain.
            # The weak SceneList release helper has the original 328-byte body and direct calls;
            # the combined source link selects its external definition at 80042B10 in USA. The
            # implicit CSceneList destructor emits a 92-byte weak copy; the linked definition
            # remains the original external one at 80042CB4 in USA.
            #
            # Weak copies include the nested holder CFunctorBase destructors and tables for byte,
            # Scene, SceneList, CTexList, CNode, SceneCallback and UnkNodePayload references.
            # The pointer association and CBase inheritance remain inferred as in csdRCObject.h;
            # these emitted names do not identify the unnamed native tables. Holder allocations
            # pass line 156, including the explicit DeleteRelease Reset overload.
            # Inline reference-copy constructors and assignment operators call the inferred
            # counted-reference helpers directly. Their weak copies have the original bodies and
            # call targets; the combined source link retains the original external definitions.
            # The combined source link includes this file's real CScene constructor, which emits
            # the scene-node-map and callback-list constructor helpers needed by Scene/Node.
            # Strings, table slots and policy values are represented; pooling, order, alignment
            # and table selection differ. The combined scene/node/project source link has a
            # 120-byte Project-to-next-object data interval, including six alignment bytes after
            # its 114-byte named extent, versus the native 104-byte span. Two locally kept
            # 12-byte holder tables have native definitions outside Project. BSS contains seven
            # one-byte empty-object temporaries at four-byte strides. After their 28-byte slot
            # span, alignment to the following 32-byte-aligned OS.c BSS adds 12 bytes in USA and
            # four in Japan/PAL.
            # The normal link retains the original project object.
            Object(NonMatching, "Game/CSD/csdmProject.cpp", cflags=cflags_csd),
            Object(Matching, "Game/fn_80293AC8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8004924C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8004962C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8004EDAC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Task.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_80165770.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TPjsEventFolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GadgetPickup.cpp", cflags=cflags_game_cpp),
            # 13 of the 14 functions and all retained data match in USA (GUPE8P), Japan (GUPJ8P) and
            # PAL (GUPP8P) once the comparison sets aside the weak copies and compiler locals that the
            # linker discards. fn_80168E64 is 0xF4 bytes against 0xFC: at each of its two file
            # checks the original copies fn_800371D8's result into r4, moves the path into r3 and
            # then loads the function pointer at 0x4 from r4; this build loads the function pointer
            # from r3 before it moves the path (Game/TGiPause.cpp's LoadTextures has the same
            # difference). The normal link retains the original object.
            Object(NonMatching, "Game/GadgetStageData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8016904C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GadgetUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80176BE4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80176C84.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/fn_8040D640.cpp",
                cflags=cflags_game_cpp,
                # The original unit retains 48 bytes of extab and 24 bytes of extabindex.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/fn_8040D714.cpp",
                cflags=cflags_game_cpp,
                # The native destructors retain 16 bytes of extab and 24 bytes of extabindex.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/fn_8040D7C4.cpp",
                cflags=cflags_game_cpp,
                # The native constructors retain 52 bytes of extab and 36 bytes of extabindex.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # Matching workaround: -inline noauto on fn_80440410.c and fn_8044BAB4.c. With the
            # library default fn_80440D58..fn_80440E80 and fn_8044C56C..fn_8044CD4C grow (e.g.
            # fn_80440E80 0x198 -> 0x404, fn_8044C5FC 0x158 -> 0x1F8); the other units from
            # fn_80442B98.c through fn_80451A6C.c build to the same code and data with or
            # without the flag. Revisit when the original unit flags are known.
            Object(Matching, "rw/fn_80440410.c", cflags=[*cflags_game, "-inline noauto"]),
            Object(Matching, "rw/fn_80442B98.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80443044.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804447B0.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80447598.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804485BC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80448CB0.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8044920C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80450D6C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80451A6C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804535C8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80454AA4.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80455D0C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80458CF8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8045A760.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8045AF28.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8045BF30.c", cflags=cflags_game),
            # Matching workaround: -inline noauto. At the default (-inline auto) fn_8045F2A0.o
            # has a .text of 0x758 bytes instead of the original 0x748 (measured). Revisit
            # when the unit's real flags are found.
            Object(Matching, "rw/fn_8045F2A0.c", cflags=[*cflags_game, "-inline noauto"]),
            Object(Matching, "rw/fn_8045F9E8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80460974.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804626F8.c", cflags=cflags_game),
            # Matching workaround: -inline noauto. At the default (-inline auto) fn_8046288C.o
            # has a .text of 0xB58 bytes instead of the original 0xAD0 (measured). Revisit
            # when the unit's real flags are found.
            Object(Matching, "rw/fn_8046288C.c", cflags=[*cflags_game, "-inline noauto"]),
            Object(Matching, "rw/fn_80463D28.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804641CC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8046528C.c", cflags=cflags_game),
            # The size and preparation helpers match; the vertex-byte counter retains twelve
            # register-word differences in its normal-attribute case.
            Object(NonMatching, "rw/fn_8046ACBC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8046FC1C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80470474.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80473E9C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80479040.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80479598.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8047CCF8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8047DB10.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8047DC90.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8047FA28.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8048053C.c", cflags=cflags_game),
            Object(Matching, "Game/fn_8000AAEC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80014E04.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8006127C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "rw/fn_80480C6C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804815F0.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80482984.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80483444.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8048349C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80483554.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804836EC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80483AFC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80485BCC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80486888.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80489B2C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8048ADE0.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8048B6AC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8048D7C0.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049043C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80491AB4.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804939DC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80497198.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80497FB4.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049952C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_80499B24.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049A78C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049A82C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049B0CC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049B14C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049B1F8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049B8BC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049EA2C.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049F2A4.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049F3F8.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049F8AC.c", cflags=cflags_game),
            Object(Matching, "rw/fn_8049FAFC.c", cflags=cflags_game),
            # The material-copy callback retains seven register-word differences.
            Object(NonMatching, "rw/fn_804A076C.c", cflags=cflags_game),
            # Matching workaround: the original calls fn_804A2F24 from fn_804A457C; the default
            # limit inlines it, an inline_max_size of 350 to 480 keeps the call. Revisit when the
            # unit's real inline settings, or a source shape that keeps the call at the default
            # limit, are found.
            Object(Matching, "rw/fn_804A2C90.c", cflags=[*cflags_game, "-pragma \"inline_max_size(400)\""]),
            Object(Matching, "rw/fn_804A869C.c", cflags=cflags_game),
            Object(Matching, "Game/fn_800150FC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80015344.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80160B18.cpp", cflags=cflags_game_cpp),
            # All 11 functions have the original's instruction words. In .sbss the original has the
            # accessor's instance pointer at 0x0 and the creation guard at 0x8, with 4 bytes that
            # nothing references between them; this source puts the guard at 0x4, so the two guard
            # relocations in fn_8016A4C8 target 0x4 instead of 0x8; that is the whole residual.
            # .sdata2 has the original's contents; its flags differ from the split object's (A
            # there, WA here) as they do for Matching units such as Game/Task.cpp. A placeholder
            # static for the 4 bytes gave the original .sbss layout in the USA object, but the USA
            # link stripped it as unreferenced. The normal link retains the original object.
            Object(NonMatching, "Game/TFogSet.cpp", cflags=cflags_game_cpp),
            # Part cleanup retains one extra element-address addi and register differences.
            Object(NonMatching, "Game/fn_80162804.cpp", cflags=cflags_game_cpp),
            # Only the constructor differs (239 words against 240): the model pointer is loaded
            # inline where the original calls the 8-byte accessor fn_800E590C. That accessor is not
            # emitted, so the source object cannot be linked; normal builds link the original.
            Object(NonMatching, "Game/BreakableOrnament.cpp", cflags=cflags_game_cpp),
            # The constructor retains inlining differences; UpdateBody lacks one switch branch.
            Object(NonMatching, "Game/fn_800E59F8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BreakObj.cpp", cflags=cflags_game_cpp),
            # UpdateBody lacks one branch of the state switch: the original's compare tree has an
            # extra blt.
            Object(NonMatching, "Game/Cage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CaptureCage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801A04C0.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_801A1FA0.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison, the same in USA (GUPE8P), Japan (GUPJ8P) and PAL
            # (GUPP8P): 28 of the 32 functions have identical words. fn_801A35AC is 33 words
            # against the original's 34, fn_801A3CE4 is 87 against 89 and fn_801A3F0C is 32
            # against 33. fn_801A3FB0 has the original's size and differs in 4 of its 101 words
            # (USA 0x801A4090-0x801A40A0): where it compares field_0x14 with field_0x10 and
            # copies the second to the first, the two values are in each other's registers.
            Object(NonMatching, "Game/fn_801A35AC.cpp", cflags=cflags_game_cpp),
            # fn_801A44DC is 0x74 bytes against the original's 0x6C, fn_801A4548 0x40 against 0x3C
            # and the map's __find_or_insert instance 0xEC against 0xF0; the other functions of
            # the original unit have identical instructions. As emitted in USA, .text is 0x14F4
            # bytes (0x10B8 in the original) and .rodata 0xC2 (0x38); the object also has .data
            # (0x50) and .sdata (0x18) sections that the original unit does not have, and its
            # .sdata2 is 4 bytes and writable (WA) where the original's is 8 bytes and allocatable
            # only (A). Normal builds link the original object.
            Object(NonMatching, "Game/fn_801A4430.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_801A54E8.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_801A61E4.cpp", cflags=cflags_game_cpp),
            # All six function bodies match. The two .sdata2 floats are pooled in the opposite
            # order (the original's first, 0x805F5818, is the one read at unit offsets 0x150 and
            # 0x2D4), and symbols.txt gives lbl_804CC828 a size of 0x10: the original's bytes are
            # the nine-byte initializer of fn_801A6790's resourceIndices[9] (02 to 0A) followed by
            # seven zero alignment bytes, where this unit emits a 9-byte array.
            Object(NonMatching, "Game/fn_801A6588.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801A687C.cpp", cflags=cflags_game_cpp),
            # NonMatching: 29/30 original functions match byte-for-byte; fn_801A7D90 (140 bytes)
            # differs in register allocation (with int Enemy::field_0x24, MWCC saves parts to r0 at
            # entry and loads field_0x24 directly into r4 instead of loading field_0x24 via r0 and
            # keeping parts in r4). Retained data matches; raw candidate vs original sizes differ
            # only from 17 dead-stripped weak functions (10 boost::shared_ptr/detail, 5
            # std::exception/bad_alloc, Fn8040Vector3::operator=, std::cos; .text 3804 vs 2796),
            # their dead-stripped RTTI/vtables (.rodata 240 vs 184, .data 132 vs 64, .sdata 56 vs
            # 40), .sbss alignment padding (1 vs 8), and two weak MSL sqrtf constants in .sdata2
            # (68 vs 56, marked WA by MWCC).
            Object(NonMatching, "Game/EnemyShield.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnemyWalker.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnemyWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TEnemySetTask.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/fn_8040D180.cpp",
                cflags=cflags_game_cpp,
                # The original keeps eight-byte extab and twelve-byte extabindex records.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/fn_801B4850.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AttackImpl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TVehicleBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TVehicleCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TVehicleCar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801B982C.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/TVehicleCarMove.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/fn_801BFB70.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/VehicleResource.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFixEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFixEye2.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFree.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFixLook.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFixLook2.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeFixLookChar.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/CameraModeGeneral.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeLookFront.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/CameraModeSetCamEdit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeSetEditor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeTestPlayer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraModeTestPlayerNoRot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectManagerPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CameraRender.cpp", cflags=cflags_game_cpp),
            # NonMatching: all five functions (fn_801E45A4..fn_801E4700) have identical instruction
            # words across GUPE8P, GUPJ8P and GUPP8P, and normal links use the original object.
            # Data residual in all three regions: original .sdata2 places 0.0f, 100.0f, the
            # conversion double and "%s %s" at 0x0, 0x4, 0x8 and 0x10 (0x18 bytes with 2 trailing
            # pad bytes, read-only); the candidate places 100.0f at 0x0, 4 pad bytes before the
            # double at 0x8, 0.0f at 0x10 and "%s %s" at 0x14 (0x1A bytes without the 2 trailing
            # pad bytes, marked writable WA). Candidate .rodata (0x15 bytes) also omits 3 trailing
            # pad bytes after the date and time strings (0x18 bytes in the original).
            Object(NonMatching, "Game/fn_801E45A4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/RenderStatic.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponAntiTankMissile.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponAutoRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801E4F70.cpp", cflags=cflags_game_cpp),
            # NonMatching: each of the 87 functions has the original's instruction words (relocations
            # aside) in GUPE8P, GUPJ8P and GUPP8P, but 57 of them sit at other offsets. The original
            # emits the __destroy functions of the five std::map/std::set trees (each with its
            # deallocate, __node_alloc, destroy and __alloc copies, and the pair destructors of the
            # two LightColli maps) as one group at the end (USA 0x801E6948-0x801E7004); the
            # candidate emits each group right after its tree's destructor. Laid out in the
            # candidate's order, 859 of the 1557 words of those 87 functions differ (branch
            # displacements included) in each region. The candidate object is also larger: it
            # defines 83 more functions in GUPE8P (0x150C bytes) and 82 more in GUPJ8P and GUPP8P
            # (0x14A8): weak copies of other units' singleton accessors, CreateStatic creators,
            # constructors and destructors, and the vector, list, map and boost::shared_ptr helpers
            # they expand, plus two local std::swap instances, whose kept copies come from earlier
            # objects in the original link. Their function-local statics and guards add .bss (0x258
            # in GUPE8P, 0x204 in GUPJ8P and GUPP8P) and .sbss (0x6C), and the helpers add three
            # .rodata strings (0x57), the sp_counted_base vtable (.data 0x18) and its RTTI (.sdata
            # 0x8). The storage named in the original's range is complete: .bss 0x1E0 and .sbss
            # 0x55 of 0x60 in every region. Normal links use the original object.
            Object(NonMatching, "Game/fn_801E5840.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponBazooka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponBigBarrel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggBazooka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponBlackBarrel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponFlashShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponBlackSword.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponCannonBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8005E26C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponGrenade.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSubMachineGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponGunBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponHandGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponItem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponTankCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_800690D8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponLightShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponVulcan.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponRingShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponRocketLauncher.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectObjectPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectParticle3DPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PJSCameraCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801C72B8.cpp", cflags=cflags_game_cpp),
            # NonMatching: after accounting for relocations, 26 instruction bodies match across
            # all three regions; the original has 2 extra weak std::vector::size wrappers (0x20
            # and 0x8 bytes, USA 0x801C81E4/0x801C8204), emits UnkCameraModeParams_8000EBB0's
            # 0xC0-byte copy constructor (declared out of line in CameraModeUser.h, so the
            # candidate references it externally and the original fallback supplies it), and places
            # GetPos before Clear (provenance inferred as unrecovered dead-stripped callers), while
            # the candidate emits 22 extra weak/inline function bodies (48 total), a 31-byte RTTI
            # string after the matching 0xD0-byte .rodata payload (0xEF total), a writable 4-byte
            # .sdata2 (original has 4 trailing zero bytes to 0x8), and .data (0x18) / .sdata (0x8)
            # support sections. Normal links use the original object.
            Object(NonMatching, "Game/SetCameraDataManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801C88A8.cpp", cflags=cflags_game_cpp),
            # NonMatching: with the 101 functions linked at their original addresses, and the extra
            # copies described below set aside with the data only they use, 37 of the 3070 .text
            # words differ in each region (26 in the instruction, 11 only in a relocated field), and
            # 3 of the 10 .sdata2 words. The 26 are register colouring (BuildTriggers 17, SetState
            # 6, UpdateSlot 3). The 11 are loads of 2.0, 0.0001 and 0.0 whose offsets differ: the
            # compiled literal pool places 0.0 after 2.0 and 0.0001, the original before them. As
            # emitted (the same in all three regions), the object also defines 47 functions that the
            # original's range does not hold (.text 0x39B0 in total against 0x2FF8): 46 weak copies
            # of header functions (27 boost shared_ptr, weak_ptr and reference-count members, among
            # them bad_weak_ptr's and std::exception's; 15 MSL vector members, six of them the
            # set-data vector's accessors; GetTaskGroup; Fn8040Vector3's copy constructor and
            # assignment; CameraMode::UnkSlot4) and a local copy of shared_ptr<CharInfo>'s
            # constructor from a weak_ptr, which only the weak lock copy calls. 23 of them are
            # called from the 101 functions, whose original calls go to copies outside this range.
            # Data that only these copies use comes on top (the original's sizes in brackets):
            # .rodata 0x9E (0x50; four strings of the boost and exception classes), .data 0x60
            # (0x20; three vtables and a base-class list), .sdata 0x2C (0x18; three RTTI records),
            # .bss 0x18 (none; CreateTaskGroup's static and its destructor-chain record) and .sbss
            # 0x5 (0x8; CreateTaskGroup's one-byte guard at 0, which puts the one-byte object that
            # list::insert copies at 4, where the original's is at 0). .sdata2 is 0x24 and writable
            # here, 0x28 and read-only in the original. The original's .rodata, .data, .sdata and
            # .sdata2 end in 2, 4, 4 and 4 bytes of padding. The other data the 101 functions use
            # have the original's bytes and relocations at the original's offsets, apart from the
            # three reordered literals and "Memory allocation failure" (0x84 here, after the extra
            # strings; 0x34 in the original); as emitted, the two words that address that string and
            # the one that addresses the .sbss object point at the moved offsets. Normal links use
            # the original object.
            Object(NonMatching, "Game/StageCameraManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801CF520.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PJSCameraMode.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PJSCameraTask.cpp", cflags=cflags_game_cpp),
            # NonMatching: all 46 retained instruction bodies match across all three regions after
            # accounting for relocations; the original places weak std::vector::end and
            # std::vector::begin wrappers before RemoveStageCameraManager (provenance inferred as
            # an unrecovered dead-stripped caller) and places __vector_imp<void *, allocator<void *>
            # >::at after sp_counted_base_impl::dispose and get_deleter (reversing the final two
            # .rodata strings: checked_deleter RTTI before "vector::at index out of range"). The
            # candidate also emits 38 extra weak/local functions (84 total, including GetTaskGroup
            # and boost/vector/exception support), .rodata 0x149 vs 0x100, .data 0x84 vs 0x28,
            # .bss 0x18 vs none (CreateTaskGroup's static), .sdata 0x30 vs 0x18, and .sbss 0x5 vs
            # 0x8 (1-byte checked_deleter padded to 8 in original; in candidate, 1-byte
            # CreateTaskGroup guard at 0x0, 3 alignment bytes, and 1-byte checked_deleter local
            # at 0x4). Normal links use the original object.
            Object(NonMatching, "Game/ExternalCameraRequest.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801CF36C.cpp", cflags=cflags_game_cpp),
            # NonMatching: after accounting for relocations, 103 of 105 original instruction bodies
            # match across all three regions (including constructor, destructor, ResetTransparency,
            # RemoveIfNotOccluding, __sinit_StageCameraPostProcess_cpp, and 98 STL/boost helpers),
            # and the StageCameraPostProcess vtable matches the original (4 entries with
            # Update(float) in the Task::Update(float) slot). StageCameraPostProcess::Update(float)
            # (0x4A8 original / 298 words vs 0x4A4 candidate / 297 words: 84 raw paired word
            # differences, 1 original-only word, 0 candidate-only) differs by a 3-way register
            # rotation (r28/r29/r30) and one mr r28, r30 in the final hit loop; std::remove_if
            # (0x7C original / 31 words vs 0x7C candidate / 31 words: 16 raw paired word
            # differences, 0 unpaired) differs by a r3/r5 register swap around the predicate copy.
            # The candidate also emits 44 extra weak/local functions (149 total) and extra support
            # data (.rodata 0x1FE vs 0x98, .data 0xAC vs 0x28, .sdata 0x44 vs 0x18, .sbss 0x31 vs
            # 0x10, .sdata2 0x1C vs 0x18). Normal links use the original object.
            Object(NonMatching, "Game/StageCameraPostProcess.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectLauncher.cpp", cflags=cflags_game_cpp),
            # NonMatching: all 40 surviving instruction bodies and .data/.bss/.sdata/.sbss match
            # once the discarded weak __dt__vector_obj (0x4C) and Singleton::s_instance copies are
            # set aside; .rodata matches on its 0x52-byte payload (the original split adds 6
            # trailing zero padding bytes to 0x58). Both the vector swap (USA 0x801D3520, 0x20
            # bytes) and compressed-pair swap (USA 0x801D3598, 0x3C bytes) are global in the
            # original but emitted STB_LOCAL under this build's inline <vector> template, and
            # unsplit caller fn_8025D818 references the vector swap externally. Normal links use
            # the original object.
            Object(NonMatching, "Game/Advertise.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AdjustLinerWorld.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AdjustLinerLocal.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AdjustOnlyAov.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/PJSCameraFactory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ActStageController.cpp", cflags=cflags_game_cpp),
            # The 25 functions of the split have identical bodies; 14 of them are placed
            # differently. The original has the list's clear, end, __tail and begin copies between
            # the task constructor and fn_801D4110 (USA 0x801D4048-0x801D4110); here clear follows
            # UnkSoundList_801D3CC8's constructor and end, __tail, operator* and begin follow
            # fn_801D4110. With the object's three extra weak bodies before fn_801D4110 set aside
            # (the Fn8040Vector3 copy constructor and assignment and the handle destructor, 0x74
            # bytes, all linker-discarded), that moves fn_801D4110 by -0xC8, operator* by -0x8C and
            # the eight functions from fn_801D41F8 to the list constructor by -0x54 (in the raw
            # object fn_801D4110 is at 0x484, the original's at 0x4D8). Data: the object lacks the
            # original's trailing padding (USA: 6 bytes of .rodata, 4 of .data, 4 of .sdata, 3 of
            # .sdata2), its .sdata2 is writable, and its .sbss has the Singleton's instance pointer
            # (4 bytes), which the original defines in an earlier unit. The source also defines
            # the std::list template functions that follow fn_801D455C in the original object
            # (USA 0x801D45C4-0x801D4B3C, still unsplit), and fn_801D455C keeps its own unit.
            Object(NonMatching, "Game/AudioLoopManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801D455C.cpp", cflags=cflags_game_cpp),
            # Every function body matches; only data placement differs. The original has
            # CharCommand's RTTI record before CharCommandManagerTask::s_name in .sdata and
            # "CharCommand" before "CharCommandManagerTask" in .rodata, the order the compiler gives
            # when the record is created before s_name's definition (a dynamic_cast or typeid naming
            # CharCommand earlier in the file; none is known). Here the record is created with
            # CharCommand's vtable at the end of the file, after s_name. Object sections, the same
            # in all three regions (compiled object vs original split): .text 0x13A4 vs 0xBF8, the
            # 32 extra functions being linker-discarded weak copies (the Singleton accessor among
            # them); .rodata 0x84 vs 0x38, .data 0x84 vs 0x48 and .sdata 0x3C vs 0x28, the compiled
            # object also holding the linker-discarded type data of the weak std::exception,
            # boost::bad_weak_ptr and boost::detail::sp_counted_base copies (three vtables and
            # bad_weak_ptr's base list in .data, three RTTI records in .sdata, their names and
            # "exception" in .rodata); .bss 0xC4 and .sbss 0x8, absent from the original split: the
            # Singleton's statics (Create's static instance and its destructor registration record,
            # the guard byte and the instance pointer), which the original defines in an earlier
            # unit and which here are weak or used only by the weak accessor copy; .sdata2 0xD vs
            # 0x10, the original's 3 extra bytes being trailing padding, and writable (WA) here
            # because the compiler marks .sdata2 so (the split marks it A). Both have the local copy
            # of Task's RTTI record. The retained objects have the same bytes and relocations
            # (offset in the object and target); besides the order above, the original has a 4-byte
            # zero gap after "CharCommand" in .rodata, after CharCommandManagerTask's vtable in
            # .data and after its RTTI record in .sdata, and 4 bytes of trailing padding in .data.
            # Linked in USA (GUPE8P), 3 of 766 .text words (relocated addresses), 12 of 14 .rodata,
            # 5 of 18 .data and 5 of 10 .sdata words differ at the same addresses, and the .data
            # that follows moves by -8.
            Object(NonMatching, "Game/fn_801D9C0C.cpp", cflags=cflags_game_cpp),
            # 109 of the 110 functions are identical in USA (GUPE8P), Japan (GUPJ8P) and PAL
            # (GUPP8P). SetAngleCommand::fn_801D9CB0 (USA 0x801DBB70, 0x8C bytes on both sides)
            # differs in 7 paired words and 0 unpaired words in each region: the original loads and
            # multiplies the z angle first and keeps the degrees factor in f4, while this build
            # converts x, y and z in argument order with the factor in f3 (a register and order
            # difference only). Each conversion as an inline function call in the sprintf arguments
            # reproduces the original order, but no out-of-line copy of such a radians-to-degrees
            # helper exists in any region or prototype, so the plain expression stays. Object
            # sections, the same in all three regions (compiled object vs original split): .text
            # 0x2A3C vs 0x2178, the 38 extra functions (0x8C4 bytes) being 37 linker-discarded weak
            # copies and one local template constructor that only one of them calls; .rodata 0x33B
            # vs 0x2F0, .data 0x458 vs 0x418 and .sdata 0x108 vs 0xF0, the compiled object also
            # holding the linker-discarded data of the weak std::exception, boost::bad_weak_ptr and
            # boost::detail::sp_counted_base copies (their three type names and the "exception"
            # string of std::exception::what, 0x50 bytes of .rodata with alignment; three vtables
            # and bad_weak_ptr's base list, 0x44 bytes of .data; three RTTI records, 0x18 bytes of
            # .sdata), and the original having 5 bytes of trailing padding in .rodata and 4 in
            # .data; .sdata2 0x98 on both sides, writable (WA) here because the compiler marks
            # .sdata2 so (the split marks it A). With those set aside, every retained object apart
            # from SetAngleCommand::fn_801D9CB0 has the original's size, bytes and relocations, and
            # each named vtable and RTTI record sits at the original's offset once the set-aside
            # data is removed (raw offsets +0x44 in .data and +0x18 in .sdata after SpringCommand's,
            # +0x50 in .rodata after "AccelerateInput").
            Object(NonMatching, "Game/fn_801DA804.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801EB194.cpp", cflags=cflags_game_cpp),
            # 47 of the 52 functions are identical in USA, Japan and PAL. The std::map copies at
            # the end differ: __destroy and its four helpers come early, erase(const Key &)
            # late, and three helpers expand calls that the original makes out of line; .rodata
            # has the two library messages swapped. See the comment at the top of the file.
            Object(NonMatching, "Game/TextureUVAnimManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FlyTypeExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DoomsEyeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WakeupByRangeEventArgs.cpp", cflags=cflags_game_cpp),
            # LightColli and LightColliMasterTask. 196 of the original's 204 functions are identical
            # in USA, Japan and PAL once relocated fields are masked (18 of them reach a copy that the
            # original keeps in an earlier unit under another name). The others: the parameter-label
            # callback at USA 0x801EEB2C (22 of 109 words, two registers exchanged), UpdateBody (1
            # paired-differing, 2 original-only and 2 candidate-only words of 187; one load scheduled
            # earlier in the original), the three __find_or_insert copies (5, 5 and 2 paired words, 2
            # original-only and 1 candidate-only each), the std::less<weak_ptr<CharInfo> > copy (4
            # original-only words: the original converts a byte result to bool) and the set tree's
            # erase (3 words: the original calls an out-of-line prefix ++ at 0x801F0F5C, which the
            # candidate lacks). The candidate also emits 113 weak copies that the original's linker
            # discarded; the original's first seven functions (map begin, end and iterator copies)
            # precede everything the file defines, and the common functions change order at six
            # places. Data: .data and .ctors agree in size; .rodata (0x443 against 0x320), .sdata
            # (0xA8 against 0x68) and .sbss (0x60 against 0x38) are larger by the discarded copies'
            # data and unused bind placeholders, the candidate has a 0x4C-byte .bss for the singleton
            # that the original keeps elsewhere, and its .sdata2 is writable and 0x7B bytes against a
            # read-only 0x80. The other data objects sit at the original's offsets in all regions.
            Object(NonMatching, "Game/LightColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801DCAF4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorFly.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorHide.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorDead.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorExternalControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorHomingJump.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorOttotto.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorSliding.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorLanding.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorLaunch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorStream.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorIdle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CommonBomb.cpp", cflags=cflags_game_cpp),
            # 51 of the 58 functions are identical. The others differ in USA, Japan and PAL alike
            # (paired-differing words + unpaired words): fn_801D6858, fn_801D6644, fn_801D6340 and
            # fn_801D615C 1 + 0 each (the slot offset of the final loop starts as a copy of the
            # index register, `mr`, in the original and as `li 0` here), fn_801D54F4 and
            # fn_801D53C4 0 + 2 on each side each (where id is zero-extended), fn_801D5678 10 + 4
            # on each side (the order of the search setup and the register of priority). Data: the
            # retained bytes agree, but the object lacks the original's trailing zero padding (in
            # all three regions: 3 bytes of .rodata, 4 of .data, 4 of .sdata, 3 of .sbss, 1 of
            # .sdata2), and its .sdata2 is writable.
            Object(NonMatching, "Game/AudioManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801DDDD4.cpp", cflags=cflags_game_cpp),
            # 48 of the 53 functions have identical instruction words; USA, Japan and PAL alike: 19
            # paired-differing words + 29 unpaired words in the original only + 9 in the candidate
            # only, and the candidate also emits a weak copy of std::less::operator() (11 words);
            # the original calls its copy in another file (0x801AC308). The original
            # keeps three inline calls in the std::map template group that the candidate expands:
            # allocator::destroy calls the value pair's destructor (8 + 2 in the candidate only),
            # allocator::construct calls the pair's copy constructor (10 + 7 in the candidate only;
            # its copy, 0x44 bytes, is missing) and __tree::erase(iterator) calls the iterator's
            # increment (1 word; its copy, 0x30 bytes, is missing). The template group is in another
            # order (the candidate emits __tree::__destroy right after __tree::~__tree, the original
            # after comp, the same difference as in the other <map> users), and the library's two
            # diagnostics are in the opposite order in .rodata, so allocate and __insert_node point
            # at each other's string. Raw sections (candidate against original, bytes; the same in
            # all three regions): 52 function bodies against 53 (the two missing copies above,
            # plus the extra std::less copy); .rodata 82 against 88, .data 28 against 32, .sdata 22
            # against 24, .bss 0x34 against 0x38 and .sdata2 5 against 8, each difference being the
            # original's trailing zero padding; the retained data agree apart from the swapped
            # diagnostics, and the candidate's .sdata2 is writable.
            Object(NonMatching, "Game/DeltaMorphAnimManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PickupCharInfo.cpp", cflags=cflags_game_cpp),
            # TGameDefaultParam. 68 of the 74 functions are identical. The others differ in USA,
            # Japan and PAL alike (paired-differing words + unpaired words): fn_801DF0D0 3 + 0,
            # fn_801DF914 9 + 0, fn_801DFB0C 18 + 0 and fn_801DFFB4 15 + 1 original-only + 1
            # candidate-only (register choice; fn_801DFFB4 also stores the line end with stbx),
            # fn_801DFDEC 1 + 1 original-only (null test: cmplwi and mr against mr.) and
            # fn_801E0194 2 + 2 original-only (the switch's branches). Raw object (the same in all
            # three regions): the candidate defines 89 function bodies against the original's 74;
            # the 15 extra are 14 weak copies of library functions that the original calls
            # elsewhere (std::exception, std::runtime_error, the MSL string and _RefCountedPtr
            # members, boost::bad_function_call and the boost::function helpers) and one local
            # std::swap of boost's any_pointer. .sbss is 45 bytes against 16 (eight unreferenced
            # boost placeholders _2 to _9, 0x20 bytes, come first, so the three guard bytes sit at
            # 0x24-0x2C instead of 0x4-0xC), .sdata 32 against 24 (the bad_function_call RTTI at
            # its end), and .sdata2 is writable where the original's is read-only. In the original
            # the three weak vtables in .data are zero-filled (no relocations), and .rodata and
            # .data end with padding. With relocated fields masked, the retained bytes of .rodata,
            # .data, .sdata and .sdata2 are the original's.
            Object(NonMatching, "Game/fn_801DED34.cpp", cflags=cflags_game_cpp),
            # 36 of the 40 functions are identical. The others differ in USA, Japan and PAL alike
            # (paired-differing words + unpaired words): TObjBGM::fn_801D7088 20 + 8 in the
            # original only (it switches on the state again inside case 1), TObjBGM::fn_801D71EC
            # 49 + 1 in the candidate only (the play-time table search), fn_801D78C4 61 + 1 in the
            # candidate only (the priority test written out three times) and fn_801D7A50 11 + 0
            # (r29 and r30 exchanged). Data: the retained bytes agree, but the object lacks the
            # original's trailing zero padding (in all three regions: 6 bytes of .rodata, 4 of
            # .data, 4 of .sdata, 6 of .sbss, 7 of .sdata2), and its .sdata2 is writable.
            Object(NonMatching, "Game/TObjBGM.cpp", cflags=cflags_game_cpp),
            # Game/fn_801D844C.cpp, Game/fn_801D88EC.cpp and Game/fn_801D9964.cpp are three files,
            # as their .sdata2 pools show (USA addresses): "" at 0x805F5E00 is followed by 7 zero
            # bytes before the 4-byte constant at 0x805F5E08 (one file would place it at
            # 0x805F5E04), 60.0f at 0x805F5E48 by a zero word, and the pool from 0x805F5E50 repeats
            # 0.0f and 100.0f from the pool before it.
            # 8 of the 9 functions of the original object are identical (the object defines no
            # other function bodies). UnkSoundData_801D8890::fn_801D852C differs in
            # USA, Japan and PAL alike by 5 + 0 words (paired-differing + unpaired): the record's
            # address and the zero-extended id have r5 and r6 exchanged. Data: the retained bytes
            # and relocations agree, but the object lacks the original's trailing zero padding (in
            # all three regions: 7 bytes of .rodata, 4 of .data, 7 of .sdata2), and its .sdata2 is
            # writable.
            Object(NonMatching, "Game/fn_801D844C.cpp", cflags=cflags_game_cpp),
            # 14 of the 16 functions of the original object are identical. The others differ in USA,
            # Japan and PAL alike (paired-differing words + unpaired words):
            # UnkSound_801D9888::fn_801D898C 2 + 1 in the candidate only (the first volume
            # adjustment loads the volume into r5 and copies it to r28, where the original loads it
            # into r28 directly) and UnkSound_801D9888::fn_801D9688 0 + 2 in the original only (it
            # tests bit 0x1 of flags again after the null test of position).
            # The object also defines 26 function bodies that the original object does not: 25 weak
            # copies of header inline functions (the boost shared_ptr, weak_ptr<CharInfo>,
            # shared_count, weak_count and sp_counted_base members, boost::bad_weak_ptr and
            # std::exception, std::sin, std::cos and Fn8040Vector3::operator=) and one local copy of
            # the template constructor shared_ptr<CharInfo>(const weak_ptr<CharInfo> &). Both
            # objects' functions call the weak_ptr and shared_ptr constructors, destructors, lock
            # and expired, std::sin, std::cos and operator= out of line; the other copies are used
            # only by these copies and their virtual tables. The original's calls reach copies
            # defined outside its object.
            # Data: after the two weak sqrtf constants (16 bytes, discarded by the linker), the
            # .sdata2 bytes agree, but the object lacks the original's 4 bytes of trailing padding
            # and its .sdata2 is writable; its .rodata, .data and .sdata hold only the boost and
            # std::exception copies' records and names, which the linker also discards.
            Object(NonMatching, "Game/fn_801D88EC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801D9964.cpp", cflags=cflags_game_cpp),
            # GameSystem. NonMatching: 15 of the 16 function bodies of USA (GUPE8P) and 14 of the
            # 15 of Japan (GUPJ8P) and PAL (GUPP8P) have the original's instructions in every
            # word. The other one, CreateStatic<UnkFileIndex_801E2878>::Create (55 words), has 2
            # paired differing words and no unpaired ones in each region: before the second loop
            # of the inlined constructor the original stores the path count (stw r8,0x68(r4)) and
            # then loads the loop's first offset (li r3,0x64), and the source has the two the
            # other way round (USA 0x801E290C, Japan 0x801E2C28, PAL 0x801E2C1C).
            # Extra bodies: the candidate object also defines six weak functions that the
            # original object does not contain: Singleton<UnkManager_80117514>::Instance and
            # Singleton<EffectManagerPJS>::Instance, which the original only calls, and what they
            # pull in: CreateStatic<EffectManagerPJS>::Create, the constructor and destructor of
            # EffectManagerPJS and the destructor of EffectManagerUSA. Their statics come with
            # them, and the candidate also defines Singleton<UnkObject_801E59B8>::s_instance,
            # which the original only references (.bss 0xF0 bytes against 0x80 in USA, .sbss 0x50
            # against 0x40). The .bss and .sbss relocations of fn_801E1BD4, the four Singleton
            # accessors and Create therefore differ from the original object's; these extras set
            # aside, the remaining variables keep the original's order.
            # Data: .rodata, .data, .sdata and .sdata2 agree with the original on every byte and
            # relocation the candidate has; the original ends .rodata with 2, .data with 4 and
            # .sdata2 with 4 bytes of padding, and the candidate's .sdata2 is writable.
            Object(NonMatching, "Game/GameSystem.cpp", cflags=cflags_game_cpp),
            # The constructor of UnkObject_801E29CC and its Singleton pointer; the original file
            # name is unknown.
            Object(Matching, "Game/fn_801E29CC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/LineTarget.cpp", cflags=cflags_game_cpp),
            # NonMatching: 23 of the 24 functions are identical in every word and relocation in USA
            # (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). fn_801E3404 (393 words) has 2 paired
            # differing words and no unpaired ones: in the test of button bit 0x10 that ends the
            # condition for returning 2 (Update's state 4), the source forms the address with addi
            # r0,r30,0x30 and lwzx where the original has add r3,r3,r30 and lwz r0,0x30(r3) (USA
            # 0x801E383C, Japan 0x801E3B58, PAL 0x801E3B4C).
            # Extra bodies: the candidate object defines 50 functions in each region, the 24 original
            # ones and 26 copies that the original object does not define: 9 that it calls or
            # (fn_80039ED4) references from TPauseManager's vtable, and 17 that only those copies
            # call or reference from their vtables. 25 are weak:
            # Singleton<UnkManager_80117514>::Instance, fn_80177D1C, HandleUser's destructor and
            # fn_80039ED4, seven boost::shared_ptr/weak_ptr<Mission::Mission> members, nine
            # boost::detail shared_count/weak_count/sp_counted_base members, boost::bad_weak_ptr's
            # constructor, destructor and what, and std::exception's destructor and what. One is
            # local: the shared_ptr<Mission::Mission> constructor from a weak_ptr.
            # Data: the retained bytes and relocations agree in every region once the candidate-only
            # data is set aside: the weak vtables, local RTTI records and type-name strings of the
            # boost and exception copies the linker discards, the weak Singleton/CreateStatic
            # statics in .sbss and .bss, fn_80177D1C's weak static in .sbss (which moves the
            # original's two .sbss variables 4 bytes up) and two local 0xC-byte destructor records
            # in .bss. The original ends .rodata with 5 and .data with 4 bytes of padding, ends
            # .sdata with 4 bytes of padding after TPauseManager's 8-byte RTTI record, and its
            # .sdata2 is not writable.
            Object(NonMatching, "Game/fn_801E2E30.cpp", cflags=cflags_game_cpp),
            # NonMatching: 16 of the 17 original function bodies match identically across GUPE8P,
            # GUPJ8P and GUPP8P; only fn_801E7094 differs at its trailing bit-0 return (candidate
            # 0x6C bytes uses addic/subfe/clrlwi where the original 0x74 bytes emits
            # cmplwi/bne/li/b/li). The candidate also emits 32 additional weak/local function
            # bodies per region, growing raw .text (0x608 -> 0xD70), .rodata (0x78 -> 0xC3),
            # .data (0x38 -> 0x94) and .sdata (0x20 -> 0x38), and its .sdata2 (0x10) is writable.
            # Normal links use the original object.
            Object(NonMatching, "Game/Target.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/TargetManageTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CommandCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/UnkOwnerSet_80260E48.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FootingRoll.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FootingBreak.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecBarrier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecBomb.cpp", cflags=cflags_game_cpp),
            # All 49 functions have identical instructions apart from 14 raw differing words, all
            # immediate offsets into .rodata (6 in the preload hook 0x802647B8, 8 in the
            # constructor 0x802655E0), and the other sections match once the linker-discarded weak
            # and local copies are set aside. The original's .rodata has 0x28 unreferenced zero
            # bytes this object does not: 0x1C at its start, in front of the three axes of
            # FrameRotationAxes.h and the TNumEdit names, as in CircusPole, and 12 after the
            # CharaColliBase name. The axes and the strings after them sit 0x1C or 0x28 lower here.
            # That moves those 14 offsets, the targets of the code relocations into that part of
            # .rodata (they reach the same data, e.g. OnDraw's pair at .text+0x142/0x14A reaches
            # .rodata+0x230 in the original and .rodata+0x208 here) and the .rodata addends of four
            # data relocations (the descriptor name, two RTTI names and s_name).
            Object(NonMatching, "Game/ElecCoreWall.cpp", cflags=cflags_game_cpp),
            # 84 of the 85 functions have identical instructions and relocations once the weak and
            # local copies are set aside. The data matches by contents in an object-relative
            # comparison that sets those copies and the alignment aside. As raw relocatable
            # sections the compiled object's .data, .rodata and .sdata are 0x204, 0x3E4 and 0x9C
            # bytes against the original object's 0x1EC, 0x2BC and 0x5C in all three regions; no
            # link with the compiled object was made, so what a link would keep is not measured.
            # Search (0x801540F0) differs in 3 words (f2 and f3 swapped for 1 - fraction and 25, and
            # the operand order of one fmuls). The compiled .sdata2 is writable (WA) where the
            # original's is allocatable only (A).
            Object(NonMatching, "Game/ElecSearchLight.cpp", cflags=cflags_game_cpp),
            # Compared as relocatable objects, with the weak and local copies the linker discards
            # removed and the local names and the data section alias (@2 against ...data.0)
            # resolved, 36 of the 37 functions have identical instructions and relocations. In a
            # diagnostic link of this object (normal builds link the original object), 17 of the 37
            # functions have identical raw words in each region; fn_80156C78 aside, the others
            # differ only in address operands, as code and data after it are placed at other
            # addresses. fn_80156C78 (0x80156C78) is 0x4A8 bytes
            # against the original's 0x4A4: aligned, 16 of its 297 words differ (274 by position).
            # Its switch on the state compares 1, 0 and 3 (9 words) where the original compares 2
            # and 0 and sends every value above 2 to the code after the switch (8 words, as for a
            # fourth case label leading there; nothing in this file sets a state above 2), and for
            # both codes a split creates, the original calls operator new before the fn_8040CDA8
            # and fn_8040CDD0/fn_8040CD74 calls that build the position (they are part of the
            # argument evaluation), where this build calls it after them (4 words placed after the
            # 8-word block instead of before it). Compared by contents with the absent copies set
            # aside, every data object matches except a 0x54-byte block at the start of the
            # original .data (the RTTI base lists of Player::PlayerCommand and of an unnamed class
            # derived from it, then 13 zero words) and the CharCommand and Player::PlayerCommand
            # RTTI records and names it refers to (.sdata 0x14 bytes, .rodata 0x24 bytes): no code
            # in this file uses commands, and the declarations that emitted them are not
            # identified. The literal "ElecSecurityCode" that the constructor passes to
            # fn_8015CB88 (0x80157518/0x80157520) is in another place in .rodata: the original has
            # it directly after s_targetHeights, before the bind_t type name and "Memory allocation
            # failure", and this build emits it after those two strings, directly before
            # "SECURITY.BIN", so the 0xF8 bytes between s_targetHeights and "SECURITY.BIN" hold the
            # same three strings in another order. Set aside: the TNumEdit subclasses' RTTI records
            # and names, the weak vtables of std::exception, boost::bad_weak_ptr and sp_counted_base
            # with their RTTI records and names, and the placeholders _2 to _9.
            Object(NonMatching, "Game/ElecSecurityCode.cpp", cflags=cflags_game_cpp),
            # Every function except UpdateBody is identical in every word and relocation, and the
            # data matches once the linker-discarded weak copies are set aside. UpdateBody
            # (0x80157F24) is 0x26C bytes against the original's 0x280: the original subtracts the
            # two positions with the out-of-line copy of operator- (0x8000AD64) and calls the
            # smart pointers' operator-> out of line for them (0x800CD638 and 0x80096434), keeping
            # the first result in r30, nine instructions where this build has four (it loads both
            # pointers in place and calls the subtraction itself). Aligned, that is the only
            # difference; the 0x14-byte shift after it makes 125 of the original's 160 words differ
            # by position.
            Object(NonMatching, "Game/ElecSecurityCodeGenerator.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecBlock.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SpringPanel.cpp", cflags=cflags_game_cpp),
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). The original expands fn_8015A858 and fn_8015A818 (owner load,
            # null test, call to fn_800C9A64 or fn_800C996C) into Gadget::IsFinished and still
            # emits both as functions, which BreakableOrnament::IsFinished calls; with -inline
            # noauto they stay calls (IsFinished is then 0x70 bytes against 0xAC). Revisit if the
            # original's flags or an inline declaration that reproduces both are found.
            Object(
                Matching,
                "Game/Gadget.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/fn_8015AA84.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GadgetCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8015D2EC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GadgetCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GadgetCommonData.cpp", cflags=cflags_game_cpp),
            # 25 of the 28 functions have identical words and relocations in USA (GUPE8P), Japan
            # (GUPJ8P) and PAL (GUPP8P). The comparison of the compiled object sets aside 15 weak
            # functions, three weak objects and five local objects; the retained data bytes and
            # relocation targets then agree (the compiled .sdata2 is writable, and the original's
            # ends with alignment after its last float). fn_8015F018 is 0x9C bytes against 0xA0: the original keeps operator new's
            # result for the random number generator in r31 across the call to
            # __ct__11Unk8040CB2CFUi (USA (GUPE8P) 0x8040CB2C) and stores that, where this build
            # stores the call's returned this (no r31 save and restore, one mr more). The
            # TObjEffCrash3DR constructor (0x8015E27C) is 0x2F8 bytes against 0x2F4: registers
            # differ for the world and the node search's counter and hierarchy, the counter's offset
            # starts from li instead of mr, and the found atomic is loaded into r0 and copied to r26
            # (one mr more). The TObjEffCrash3DRChildObj constructor (0x8015DDA8) sets up the two
            # arguments of fn_8040BAC4 in the other order (2 words). The 4-byte difference moves the
            # functions from 0x8015E570 to 0x8015F018 by 4. Normal builds use the original object.
            Object(NonMatching, "Game/GadgetCrash3D.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8015F5D8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SecurityLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BreakWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Catapult.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DamageBlock.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Door.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggBalloon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Footing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Elevator.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FootingMovable.cpp", cflags=cflags_game_cpp),
            # Word by word against the split original object (USA, Japan and PAL alike), with the
            # linker-discarded weak and local copies set aside: 56 of the 58 functions have
            # identical words and relocations. The preload hook (0x8014BD6C, USA) and the constructor (0x8014CB98)
            # differ in 3 words each, all immediate offsets into .rodata: the original's .rodata has
            # 0x1C unreferenced zero bytes after the three axes of FrameRotationAxes.h, between the
            # TNumEditFloat and CharaColliBaseCharInfo names, and 12 zero bytes after the
            # CharaColliBase name, which this object does not have (as in ElecCoreWall), so the
            # strings after them sit 0x1C or 0x28 lower here, which also moves the .rodata addends
            # of the data relocations to them. In .data the original keeps the discarded weak
            # vtables between the kept base-class lists as zero-filled holes, as in Spring.
            Object(NonMatching, "Game/StretchGrass.cpp", cflags=cflags_game_cpp),
            # 93 of the 96 functions have identical instruction words and relocations in USA, Japan
            # and PAL. The original's .rodata has two blocks that this object lacks, of unknown
            # source: after the TNumEdit type names, three 16-byte groups that each start with
            # 1.0f followed by 16 zero bytes (the 1.0f groups follow the TNumEdit names in four
            # other files' .rodata too), and 12 zero bytes after the CharaColliBase type name.
            # They move the later strings by 0x4C, so the FireBall constructor differs in the 3
            # words that address its strings from the unit's .rodata base. The MotionSequenceModule
            # destructor (inline: EnemyMotionSequenceModule's destructor at 0x8018EAA4 expands it)
            # is emitted after ~Vine here and between UpdateSequences and SetupSequences in the
            # original, which moves the functions in between by 0x48 bytes. In GetLoseDistanceSq
            # (2 words) the original loads the radius before the 10.0f constant.
            # FireBall::UpdateClumpPosition is 19 words against the original's 23 (0x4C bytes
            # against 0x5C; 17 of the 19 common positions differ): the original calls the smart
            # pointer's operator-> out of line for the character info's position (0x8014E46C, USA)
            # and keeps the object in the saved r31; this build loads the pointer inline and saves
            # no register. Both copy the same three floats to the same stack slots.
            Object(NonMatching, "Game/Vine.cpp", cflags=cflags_game_cpp),
            # All 106 functions have identical instructions and relocations, and the .data,
            # .rodata and .sdata objects match once the linker-discarded weak and local copies are
            # set aside. Two placement differences remain: the tree's __destroy and the allocator
            # helpers it calls follow the tree's destructor here instead of coming first among the
            # tree members at the end of the code, where clear also comes before insert in the
            # original (the map units show the same placement); and the int-to-float constant of
            # .sdata2 follows ElecBarSub::Update's literals instead of preceding
            # ElecBarSub::UpdateModelMatrix's. As raw relocatable sections, with those copies
            # included, the compiled .text, .rodata, .data, .sdata, .sbss and .sdata2 are 0x41CC,
            # 0x3B3, 0x2C4, 0x9E, 0x41 and 0x90 bytes against the original object's 0x2A18, 0x230,
            # 0x220, 0x60, 0x28 and 0x80 in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P), and the
            # compiled .sdata2 is writable (WA) where the original's is allocatable only (A). A
            # normal build links the original object.
            Object(NonMatching, "Game/ElecBar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SuperComputer.cpp", cflags=cflags_game_cpp),
            # Compared as relocatable objects, all 54 functions have identical instructions and
            # relocations once one local alias is resolved: the constructor's two relocations of the
            # 0xC-byte local object at .data+0 name it @2 in the original and the section symbol
            # ...data.0 here. The .data, .rodata, .sdata and .sbss objects and symbols match once
            # the linker-discarded weak and local copies are set aside. Linked into USA, Japan and
            # PAL executables (a diagnostic build only; the normal build links the original object),
            # 51 of the 54 functions have identical raw words: the original's .sdata2 has the
            # int-to-float conversion constant (0x805F6540, USA) before UpdateIdle's literals 1/3,
            # "mat1" and 0.25, where this build places it after them (0x18 bytes of .sdata2 in
            # another order), so the literals' addresses change 6 of the 126 words of UpdateIdle
            # (0x801F4C68, USA) and the word that addresses "mat1" in UpdateBreakColors (0x801F4FE4)
            # and in the constructor (0x801F5D8C). The compiler makes that constant after a
            # function's other literals, and an out-of-line function with an int-to-float conversion
            # compiled between ResetFromOwner and UpdateIdle reproduces the original order: the
            # original most likely compiled such a function there that the executable does not have
            # (its body is unknown), as in ElecBar.
            Object(Matching, "Game/fn_801F42C8.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/ElecCoreProgram.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801F6488.cpp", cflags=cflags_game_cpp),
            # 37 of the 38 functions have identical instructions and relocations in USA, Japan and
            # PAL. The constructor is 186 words against the original's 188: the original converts
            # the lock() result with a bool conversion (addic/subfe on the copy constructor's
            # result, then clrlwi. after the temporary is destroyed), where this source compares
            # attack.get() after the temporary is destroyed (lwz/cmplwi); this tree's shared_ptr
            # has no bool conversion. The later words move by 8 bytes, so 113 words of the
            # function differ in the object comparison. With a bool conversion added to shared_ptr
            # and used as the if condition the constructor matches, and that build passes the
            # whole-object comparison once the linker-discarded weak and local copies are removed.
            Object(NonMatching, "Game/ElecFireWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecCristalWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecKyuu.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MagmaGuard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/JumpBoard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/LongSpring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PoisonGas.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison, the same in USA (GUPE8P), Japan (GUPJ8P) and PAL
            # (GUPP8P): the 5 functions have the original's words and relocations (0 differing
            # words, positional and aligned), and .data matches. .sdata2 is 0x9C bytes here and
            # 0xA0 in the original split: the first 0x9C bytes agree and the original's last 4
            # are zero alignment (USA 0x805F95F4); the original's section is read-only (A) and
            # this object's is writable (WA). The original's .rodata is 0x188 bytes against 0x168
            # here: the split gives it the string "boost::detail::sp_counted_base" (0x1F bytes and
            # 1 padding byte, USA 0x8050A950), which nothing in the DOL references and this source
            # does not emit. That string's owner and the file's end at USA 0x802FAB88 are
            # provisional: the next .rodata block (0x8050A970) starts with the type names that
            # begin other gadget files' .rodata and has its own, referenced copy of the string,
            # but nothing places the string or the next function (0x802FAB88) in one file or the
            # other. The .rodata residual follows from that boundary.
            # The original file name is unknown. Normal builds link the original object.
            Object(NonMatching, "Game/fn_802FA9C0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggLastMech.cpp", cflags=cflags_game_cpp),
            # Comparison of the compiled relocatable object with the original split object, the
            # same in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). Offsets are section offsets.
            # - .text: the 10 functions have the original's words and relocations (0 differing
            #   words, positional and aligned). The compiled section is 0x56C bytes against 0x368:
            #   it also has 7 weak shared_ptr, shared_count and sp_counted_base functions (0x204
            #   bytes) that the original object lacks.
            # - Raw sizes of the data sections, compiled against original: .rodata 0x7B and 0x60,
            #   .data 0x58 and 0x48, .sdata 0x1C and 0x18, .sdata2 0x5 and 0x8.
            # - The compiled sections end with weak copies that the original object lacks:
            #   sp_counted_base's type name (0x1F bytes at .rodata 0x5C, after 3 padding bytes),
            #   its vtable (0x18 bytes at .data 0x40) and its RTTI record (8 bytes at .sdata 0x14).
            #   Without them the compiled contents are 0x59 bytes of .rodata, 0x40 of .data and
            #   0x14 of .sdata.
            # - The original sections end with zero bytes after their last object: 7 in .rodata, 4
            #   in .data, 4 in .sdata and 3 in .sdata2.
            # - With those set aside, .rodata, .sdata and .sdata2 match. .data does not: the
            #   original has 4 zero bytes at 0x24, right after the EGG_LASTMECH descriptor (USA
            #   0x8055A81C in the original DOL), that nothing references. Its RTTI base list and
            #   EggLastMechTask's vtable are therefore at 0x28 and 0x34, with relocations at 0x28,
            #   0x34, 0x3C and 0x40, where the compiled object has them at 0x24 and 0x30, with
            #   relocations at 0x24, 0x30, 0x38 and 0x3C. The cause is not established.
            # - .sdata2 has flags A in the original and WA here.
            # No link was made with the compiled object in place of the original, so which of the
            # weak copies a link keeps and where the compiled data would be linked are not
            # measured. Normal builds link the original object.
            Object(NonMatching, "Game/EggLastMechTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BAGunShip.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BAMine.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BAShield.cpp", cflags=cflags_game_cpp),
            # 81 of the 83 functions of the original split object are identical in every word and
            # relocation (local names resolved; USA, Japan and PAL alike; addresses below are
            # USA's), and every function starts at the original's offset. Counts: positional =
            # word i against word i; aligned = instructions matched up, as paired-differing,
            # original-only and source-only words.
            # - Balloon::OnCommand (0x800E6AF0), 35 words each: the original copies the command
            #   pointer to r31 inside case 0x14, after the m_type test (0x800E6B18); the compiled
            #   code copies it in the prologue. Positional: 7 words differ. Aligned: 1
            #   original-only and 1 source-only word (the moved copy) and 1 paired-differing word:
            #   the beq into the case keeps its word, but it and the lwz it reaches sit one word
            #   later here, and the b past the case keeps its target, but its displacement is one
            #   word shorter here; which of the two pairs as differing depends on whether branch
            #   targets or raw words are compared.
            # - Balloon::UpdateBody (0x800E6FC8), 226 words each: in STATE_START the vector built
            #   from X, Y and Z is at sp+0xA4 in the original and at sp+0x50 here, and the other
            #   cases' vectors sit 12 bytes higher here. Positional: 30 words differ, all stack
            #   offsets of addi and stfs instructions; aligned: the same 30 pairs.
            # Data: once the 102 linker-discarded copies are set aside (77 weak, 25 local; the
            # original keeps four of the weak vtables as zero-filled holes in .data), the bytes of
            # .rodata, .data, .sdata, .sbss and .sdata2 match the original by contents. The
            # original's .sdata2 is allocatable (A, 0x2) and this object's writable and
            # allocatable (WA, 0x3).
            Object(NonMatching, "Game/Balloon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BatteryArmy.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BatteryBlackKiller.cpp", cflags=cflags_game_cpp),
            # Walker: fn_801B62C4 loads the unit's .data address into r4 instead of r5 (2 words).
            Object(NonMatching, "Game/Walker.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/ThrowBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WaitInitialize.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8020D1E8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/KnucklesMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WalkerModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcKnuckles.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcSonic.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcEggMonitor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcDoomsEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcMaria.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MariaMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcTails.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/TailsMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TailsTail.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcOmega.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/OmegaMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcEspio.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EspioMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcVector.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/VectorMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcRouge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/RougeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcBee.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BeeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BeeFeather.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcAmy.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AmyMotion.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/AirSaucer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AirWing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AirWingCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AirWingModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801B42E0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BlastBreak.cpp", cflags=cflags_game_cpp),
            # 8 of the 9 functions are identical in every word and relocation target. ProcessHits
            # has 136 words against the original's 138; by position 67 of the 136 common words
            # differ, plus 2 unpaired original words. Aligned, 4 words differ (branch displacements
            # at +0x40, +0x98 and +0x114, and the loop branch at +0x210, +0x208 here), 2 are
            # original-only and none source-only: after locking the character info, the original
            # tests the locked pointer a second time (cmplwi r3,0 and beq at USA (GUPE8P)
            # 0x800ED67C-0x800ED680, Japan (GUPJ8P) 0x800EDA28-0x800EDA2C and PAL (GUPP8P)
            # 0x800EDA64-0x800EDA68). The cause is not established (possibly an inline helper). The
            # 30 relocation targets of ProcessHits are the same, in the same order. With the copies
            # the link discards set aside (vtables, type records and name strings of std::exception,
            # boost::bad_weak_ptr and sp_counted_base: 4 .rodata, 4 .data and 3 .sdata objects), the
            # 25 data objects equal the original's in contents and relocations. The compiled .sdata2
            # is WA (0x3) where the original's is A (0x2). The comparison is the same in all three
            # regions.
            Object(NonMatching, "Game/BlockChange.cpp", cflags=cflags_game_cpp),
            # 62 of 66 functions are identical in every word and relocation. The three record
            # lookups fn_80301D04, fn_80301D90 and fn_80301E1C each differ in one word, the id
            # comparison: the original has cmpw r0,r3 (0x7C001800 at 0x80301D1C, 0x80301DA8 and
            # 0x80301E34) where the direct comparison of the record's id with the parameter gives
            # cmpw r3,r0. UpdateBody (0x80302CC4) is 78 words instead of 79: after the state's
            # comparison with 0 at 0x80302DC4, the original branches twice to 0x80302DDC (blt at
            # 0x80302DCC, b at 0x80302DD0), the tree of a switch with further empty case labels
            # whose values are unknown; with the single case 0 the blt is missing and the beq at
            # 0x80302DC8 branches 8 bytes ahead instead of 0xC. Compared position by position, 13
            # of the 78 words differ and the original's last word has no counterpart (the beq, then
            # every word after the missing blt is shifted by one). The data sections match by
            # contents once alignment is accounted for and the weak and local copies that the
            # original unit does not have are set aside: as emitted, .data is 0xC0 bytes (0x80 in
            # the original; it adds three weak vtables and a 12-byte local record) and .rodata
            # 0x213 (0x1C8), and .sdata2 is writable where the original's is read-only. Normal
            # builds link the original object.
            Object(NonMatching, "Game/BASwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_802285A0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectLocusUSA.cpp", cflags=cflags_game_cpp),
            # Matching workaround: -inline off keeps the out-of-line call to HasExtension matching
            # the original (see include/Game/UnkArchive_8004CA28.h). Revisit when the original
            # inline setting for HasExtension callers is established.
            Object(Matching, "Game/fn_8022873C.cpp", cflags=[*cflags_game_cpp, "-inline off"]),
            Object(Matching, "Game/CloseWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DefenseWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecCircuitColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetSeLoop.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetSeOneShot.cpp", cflags=cflags_game_cpp),
            # Constructor temporary cleanup, rotation registers, and literal order still differ.
            # Constructor temporary cleanup and float literal pool order still differ.
            Object(NonMatching, "Game/ElecSmallCube.cpp", cflags=cflags_game_cpp),
            # 33 of the 34 functions have the original's words and relocations, with local symbols
            # paired. UpdateBody (0x80266BAC) differs in 6 of its 174 words, in register numbers
            # only: the loads from 0x48(r1) and 0x50(r1) take f1 and f0 where the original has f0
            # and f1, the load from 0x44(r31) takes f3 instead of f0, and the three multiplications
            # that square these values read those registers; the offsets and the registers of the
            # three squares are the same. The compiled .sdata2 is writable (WA) where the original's
            # is allocatable only (A).
            Object(NonMatching, "Game/ElecFan.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Meteor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Meteors.cpp", cflags=cflags_game_cpp),
            # Constructor temporary cleanup and literal/weak metadata layout differ.
            Object(NonMatching, "Game/ElecRollHexa.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WatchCamera.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/BulletLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponLaserRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ScatteringWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DefenseShield.cpp", cflags=cflags_game_cpp),
            # 72 of the 73 functions have identical instructions and relocations once the weak and
            # local copies the linker discards are removed and local symbols are paired by the data
            # they refer to: the names differ (OnAttack loads the .sdata2 float that the original
            # calls lbl_805F6E30 and this object @547) and so can the raw offsets, since this object
            # adds data (ChangeState's lbl_8054631C at .data 0x0C is @383 at 0x3C here).
            # fn_8022440C differs in 3 words, the offsets of the two break-model records and the
            # model file name from the unit's .rodata base: the original's .rodata has two blocks of
            # zero bytes, 0x1C after the TNumEdit type names and 0xC after the CharaColliBase name,
            # that this object does not have. The constructor of DefenseSystemSetState is emitted
            # right after the DefenseSystem constructor here, where the original has it after the
            # vector constructor's helpers (0x80224928).
            # Compared by contents with the absent copies set aside, the data matches except for
            # the two zero blocks in .rodata; this object also has RTTI records and base lists that
            # the original unit does not have (TNumEdit, CharaColliBase), weak vtables
            # (SetAdapterState, std::exception, boost::bad_weak_ptr, sp_counted_base) with their
            # RTTI records, and the boost placeholders _2 to _9.
            Object(NonMatching, "Game/DefenseSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponReflector.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSplitter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponVacuumPod.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ArkCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireBase.cpp", cflags=cflags_game_cpp),
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). UpdateChildren (0x104) and OnActionChildren (0x8C) each expand
            # one recursive call to themselves while also keeping their out-of-line bodies; under
            # -inline noauto MWCC leaves the self-calls out of line (0xA0 and 0x60). Revisit if the
            # original's flags or an inline declaration that reproduces both are found.
            Object(
                Matching,
                "Game/DiablonPartsBase.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/DiablonPartsBody.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsCharge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsChargeMeter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsHead.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsShoulder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonSetData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Diablon.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/DiablonExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsHPGauge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsModelBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerSoundBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnemyAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecFootingRotate.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TestEffBelt.cpp", cflags=cflags_game_cpp),
            # Not matching: register choice in UnkLocus_802DF0E0::Draw (13 of 185 words) and
            # UnkLocus_802DF0E0::Update (4 of 82 words), the same in all three regions. The other 23
            # functions match word for word; the object also has weak copies of Fn8040Vector3's
            # default constructor and copy assignment, which the original's link dropped. The data
            # agree over their common extents: the original's .rodata and .data end in 5 and 4 more
            # zero bytes, and its .sdata2 is read-only where this one is writable. The normal builds
            # link the original object.
            Object(NonMatching, "Game/TestEffLocusMultiVtx.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sample.cpp", cflags=cflags_game_cpp),
            # Not matching: the event table (the original stores its vectors in a static
            # initialiser, which is missing with its .ctors entry and constants) and
            # fn_802D3934 (5 of the 81 words without relocations), in all three regions.
            Object(NonMatching, "Game/DiablonBehaviorEvent.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorIdle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorWipe.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireEvent.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireWipe.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsBarrier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggMeca511.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggMeca411.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EggMeca310.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison: 13 of the 14 functions have identical words and
            # relocation targets, and the data matches once the linker-discarded copies are set
            # aside (std::sqrt, sqrtf with its two weak locals and three literals, the scaled-vector
            # operator* and shared_ptr::operator->); .rodata is 0x3F bytes against 0x40 (alignment
            # padding), and the compiled .sdata2 is writable (WA) where the original's is
            # allocatable only (A). fn_802EB0C4 is 183 words against 182: by position 131 of the 182
            # paired words differ and 1 word is source-only, with the same relocation targets in
            # the same order. In the facing test the original and this build both normalise into
            # r1+0x44, build the facing vector at r1+0x50 and pass r1+0x50 and r1+0x44 to
            # fn_8040CF90 directly. The original loads the player pointer into r4 after the call of
            # fn_8040CEE8 and saves only r31. This build loads it into r30 before that call (lwz
            # r30,4(r31); stmw/lmw r30) and passes it from there (mr r4,r30).
            # Normal builds link the original object.
            Object(NonMatching, "Game/Super.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8016A9E0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CountMission.cpp", cflags=cflags_game_cpp),
            # fn_8016AF4C differs in 8 of its 67 words, its sprintf argument setup: the same
            # instructions and relocation targets in another order and with other registers. The
            # map's __tree::__destroy and its four helpers follow ~__tree here; the original has
            # them in the end-of-object tree group, which starts with find (and its two comparisons
            # and comp), __destroy, clear and insert where this build has insert (with comp), clear
            # and find. Every other function of the original has identical words and relocation
            # targets. Normal builds link the original object.
            Object(NonMatching, "Game/Mission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MissionManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/RingMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TimerCountMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TimerGoalMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TimerMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BirdModelBase.cpp", cflags=cflags_game_cpp),
            # Impl::HandleEvents differs in 21 of 108 words in all three regions: this, the payload
            # pointer and the motion work pointer swap r28-r30, and the 0xD004 case constant is
            # built in r5 instead of r3. The other 58 functions match, and so do the effect table
            # (.rodata 0x0-0x30) and the three .sdata2 literals. The object also holds what the
            # link discards: 41 more weak copies, a local shared_ptr<CharInfo>(const weak_ptr &),
            # the weak exception and boost::function vtables (.data 0x84) with their RTTI records
            # (.sdata 0x28) and name and message strings (.rodata 0x30-0xED), and the relocations
            # of all of these. Its .sdata2 is 0xC writable bytes against the original's 0x10
            # read-only bytes, whose last word is zero.
            Object(NonMatching, "Game/UnkModel_8022F058.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AirBoltModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AirBolt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequenceBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequenceManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlay2POnce.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlay2PThree.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlayEvent.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlayOnce.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlayStory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageMovie.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AdvRealMovie.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageRouteDisplay.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CsdOneShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80353808.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageStaffroll.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlayFlashback.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_803546C0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequencePlayHard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageSequenceMovieTest.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcControlFlyType.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GoalMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnemyMission.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison (addresses are the USA release's; Japan and PAL alike):
            # all 71 functions have a counterpart in this object and 70 of them have identical words
            # and relocation targets once the compiler's numbers of the string literals (@N) are set
            # aside: the game code, the boost instances and the
            # std::vector<boost::shared_ptr<Mission::BasicMessage> > instance with its helpers. The
            # other is std::remove_if, 0x70 bytes: 11 words differ by position; aligned
            # (instructions matched up, branch displacements masked), 3 paired words differ, 1 is
            # original-only and 1 source-only, register and scheduling only: the original compares
            # find_if's result in r3 and copies it to r5 afterwards, this build copies it first;
            # opcodes, relocation targets and load/store counts are identical. 66 of the 71
            # functions are in the original's relative order: the vector implementation's clear with
            # __alloc and the allocator's destroy, the shared_ptr assignment and remove_copy_if are
            # emitted elsewhere. This object also has 14 weak copies that the original unit does not
            # have and the link discards, among them the destructor of the vector's __vector_obj
            # layer, which nothing calls. The data match by contents, relocation targets included,
            # once the compiled copies that the original unit does not have are set aside: 4 .rodata
            # strings (the names and what() texts of std::exception and std::bad_alloc), 4 .data
            # objects (the std::exception, std::bad_alloc and boost::detail::sp_counted_base vtables
            # and the std::bad_alloc base list), 2 .sdata RTTI records (std::exception,
            # std::bad_alloc) and 8 .sbss objects (the boost placeholders _2 to _9). Neither object
            # has .sdata2.
            Object(NonMatching, "Game/BasicMessage.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison (addresses are the USA release's; Japan and PAL alike):
            # all 72 functions have a counterpart in this object and 71 of them have identical words
            # and relocation targets once the compiler's numbers of the string literals (@N) are set
            # aside: the other game code, std::sort with its helpers, std::ceil, the
            # boost::shared_ptr<Mission::CountMessage> members and the
            # std::vector<boost::shared_ptr<Mission::CountMessage> > instance with its helpers. Word
            # counts compare raw words. Two methods: by position (word i against word i over the
            # shorter of the two functions, with the longer one's extra words counted on their own)
            # and aligned (instructions matched up by a sequence diff, Python's difflib, with branch
            # displacements masked; paired differing, original-only and source-only words). The
            # other is fn_802ED4E0, 0xD0 bytes against 0xCC: by position 45 of 51 words differ, plus
            # 1 original-only word; aligned 3 paired differing and 1 original-only. The relocation
            # targets are the same, in the same order. The original loads the word at 0x14 again at
            # the top of each pass (lwz r0,0x14(r29)) where this build compares the value its loop
            # test has just loaded. It also keeps the record in r5 and loads the record's word at
            # 0x14 again for the second fn_802EEAF0 call (lwz r4,0x14(r5)); this build keeps the
            # record in r4 and passes the value it has just compared (mr r4,r0). 68 of the 72
            # functions are in the original's relative order: the vector implementation's clear with
            # __alloc and the allocator's destroy, and __selection_sort, are emitted elsewhere. This
            # object has 14 functions the original unit lacks, all weak copies that the link
            # discards: 10 of them of functions the game defines elsewhere, such as
            # boost::detail::shared_count's destructor, and the destructor of the vector's
            # __vector_obj layer, which nothing calls. The data match by contents, relocation
            # targets included, once the compiled copies that the original unit does not have are
            # set aside: 4 .rodata strings (the names and what() texts of std::exception and
            # std::bad_alloc), 5 .data objects (the Mission::MessageManage, std::exception,
            # std::bad_alloc and boost::detail::sp_counted_base vtables and the std::bad_alloc base
            # list), 2 .sdata RTTI records (std::exception, std::bad_alloc) and 2 .sdata2 doubles
            # (the static locals of <cmath>'s sqrtf). The original sections end in alignment padding
            # that this object lacks: 2 bytes of .rodata and 7 bytes of .sbss. The compiled .sdata2
            # is writable (WA) where the original's is allocatable only (A). Normal builds link the
            # original object.
            Object(NonMatching, "Game/CountMessage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Message.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_802EEB9C.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison (addresses are the USA release's; Japan and PAL alike):
            # all 70 functions have a counterpart in this object and 69 of them have identical words
            # and relocation targets once the compiler's numbers of the local labels (@N) are set
            # aside: the other game code, std::sort with its helpers, the
            # boost::shared_ptr<Mission::TimerMessage> members and the
            # std::vector<boost::shared_ptr<Mission::TimerMessage> > instance with its helpers. Word
            # counts compare raw words. Two methods: by position (word i against word i over the
            # shorter of the two functions, with the longer one's extra words counted on their own)
            # and aligned (instructions matched up by a sequence diff, Python's difflib, with branch
            # displacements masked; paired differing, original-only and source-only words). The
            # other is fn_802EF224, 0x118 bytes in both: by position 3 of 70 words differ; aligned 3
            # paired differing. The relocation targets are the same, in the same order. The original
            # keeps the record in r5 and loads its word at 0x14 again for the second fn_802EEAF0
            # call (lwz r4,0x14(r5)); this build keeps the record in r4 and passes the value it has
            # just compared (mr r4,r0). 66 of the 70 functions are in the original's relative order:
            # the vector implementation's clear with __alloc and the allocator's destroy, and
            # __selection_sort, are emitted elsewhere. This object has 17 functions the original
            # unit lacks, all weak copies that the link discards: 13 of them of functions the game
            # defines elsewhere, such as boost::detail::shared_count's destructor and fn_8000A950,
            # and the destructor of the vector's __vector_obj layer, which nothing calls. The data
            # match by contents, relocation targets included, once the compiled copies that the
            # original unit does not have are set aside: 4 .rodata strings (the names and what()
            # texts of std::exception and std::bad_alloc), 5 .data objects (the
            # Mission::MessageManage, std::exception, std::bad_alloc and
            # boost::detail::sp_counted_base vtables and the std::bad_alloc base list), 2 .sdata
            # RTTI records (std::exception, std::bad_alloc) and 3 .sdata2 constants (<cmath>'s two
            # sqrtf statics and the 0.0001 of the fn_8000A950 copy). The original sections end in
            # alignment padding that this object lacks: 2 bytes of .rodata and 7 bytes of .sbss. The
            # compiled .sdata2 is writable (WA) where the original's is allocatable only (A). Normal
            # builds link the original object.
            Object(NonMatching, "Game/TimerMessage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CityBombBig.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CityGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CityBombSmall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ChaosSpear.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DarkHammer.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison, the same in USA (GUPE8P), Japan (GUPJ8P) and PAL
            # (GUPP8P): 74 of the 75 functions have identical words and relocation targets once the
            # copies the linker discards (92 weak and 3 local functions, the _2 to _9 placeholders,
            # 13 local RTTI records and names, sqrtf's two weak locals and three weak vtables, which
            # stay zero-filled holes in .data) are set aside. The static initialiser
            # differs in 9 words: it addresses the four bar objects from the start of .bss, and
            # they start there here but 0xC bytes later in the original. Data: the original's .bss
            # is 0x168 bytes, with 0xC bytes before the bar objects and 0x114 after them that no
            # code in the file reads or writes (0x48 bytes here). The compiled .sdata2 is writable
            # (WA) where the original's is allocatable only (A). The other sections match by
            # contents, apart from section-end alignment. Normal builds link the original object.
            Object(NonMatching, "Game/Helicopter.cpp", cflags=cflags_game_cpp),
            # Compared as relocatable objects, 13 of the 16 functions have identical words and
            # relocation targets once the linker-discarded copies are set aside (28 weak boost and
            # std::exception instances and 22 locals: the RTTI records and name strings of their
            # classes, two local converting-constructor copies and a one-byte .sbss tag).
            # fn_802F299C (64 words) and fn_802F2A9C (41 words) each differ in 9 words, by position
            # and aligned (9 paired, none unpaired), in register choice only: the same instructions
            # in the row lookup, with the addresses of lbl_8057D6A0 and of the table in r4 and r5
            # the other way round and the sum built in r0 and r6 instead of r4 and r0. fn_802F2C1C
            # (70 words in the original, 69 here) differs by position in 20 paired raw words plus 1
            # original-only word; one more position has the same raw branch word but a different
            # relocation target, as the sequences are shifted. Aligned, 4 paired words differ and 1
            # word is original-only, with the same relocation targets: the original loads the
            # message id into r0, compares it and copies it to r31 after the early return, where
            # this build loads it straight into r31. The functions after fn_802F2C1C sit 4 bytes
            # lower because it is one word shorter.
            # Data, the same in all three regions: with the discarded copies set aside, the
            # retained contents match, but the sections end before the original's: .rodata at
            # 0x809 against 0x810, .data at 0x64 against 0x68 and .sdata2 at 0x14 against 0x18
            # (and .sbss at 0x11 against 0x18). The original's extra 7, 4 and 4 bytes are zero end
            # alignment, which the link supplies. The compiled .sdata2 is writable (WA) where the
            # original's is allocatable only (A). .sdata: the original has a zero word
            # (0x805ECA6C in USA (GUPE8P)) that no code references between the literal 2 of
            # fn_802F2C1C and s_name; this object lacks it, so s_name and the three RTTI records
            # sit 4 bytes lower and the section ends at 0x20 against the original's 0x24 plus 4
            # bytes of end alignment.
            Object(NonMatching, "Game/HintController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyShot.cpp", cflags=cflags_game_cpp),
            # The data match by contents once the 63 definitions the linker discards are set aside
            # (47 weak copies, such as boost::bad_weak_ptr's vtable, and 16 local ones, such as the
            # boost::bind placeholders _2 to _9); the original keeps zero-filled holes in .data where
            # three of those vtables were, and its .rodata and .sbss end with 1 and 3 bytes of
            # alignment padding. .sdata2 is writable (WA) here and allocatable only (A) in the
            # original.
            Object(Matching, "Game/BulletChaosSpear.cpp", cflags=cflags_game_cpp),
            # Every function except UpdateBody, the retained data and all retained relocations
            # match once the linker-discarded definitions (44 weak copies and nine local ones,
            # among them a converting constructor, RTTI records and literals) are set aside. Normal
            # builds link the original object; the source object was linked only as a separate
            # diagnostic. UpdateBody differs in 3 words, all register colouring: the bounce
            # update's subtraction, 0.8 literal load and multiply-add use f1 and f2 the other way
            # round. Opcodes, relocations and load/store counts are identical.
            Object(NonMatching, "Game/FallRoad.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8017B50C-0x8017DBCC
            # (170 functions: the enemy headers' inline members for EggPawn's vtable, EggPawnBase,
            # EggPawn and EnemyTemplate<EggPawnBase, EggPawnAI> with 34 adjustment thunks) and its
            # data, the .sbss from the enemy headers' function-local statics at 0x805EF340 on.
            # Normal builds and the BkWingSmall and BkWorm diagnostic link the original object, so
            # no link shows what happens to the definitions only this build has. Relocatable
            # comparison, the same in USA, Japan (GUPJ8P) and PAL (GUPP8P), with those definitions
            # set aside (22 weak function copies: boost's smart pointer and count members, the
            # members of std::exception and boost::bad_weak_ptr and Fn8040Vector3's copy constructor
            # and assignment; the contents of the weak vtables of std::exception,
            # boost::bad_weak_ptr and boost::detail::sp_counted_base (the original has zero bytes of
            # their sizes there) and the type records of the last two; the type records of
            # CharaColliBaseCharInfo, TNumEditHex, TNumEditInt and TNumEditFloat at the start of
            # .sdata; and 17 destructor records in .bss for the shared AI states' instances; nothing
            # here refers to the last two groups): 163 of the 170 functions have identical
            # instructions and relocation targets. ~EggPawn has EnemyTemplate<EggPawnBase,
            # EggPawnAI>'s destructor expanded (61 words against 36; the original calls it, and this
            # build emits its copy after EggPawn's constructor instead of after ~EggPawn).
            # EggPawnBase's slots fn_80180C58 and fn_8019B4D0 differ in 2 words each: the original
            # loads m_status before the link register save, as this compiler does for a const this.
            # fn_8019B3A0 (28 words) loads the weapon type after building the owner temporaries,
            # where the original loads it first, and gives this and the two temporaries' flags other
            # registers. fn_8017D22C (6 words) places its descriptor and its named copy in each
            # other's stack slots. fn_8017B8F4 (3 words) and fn_8017D810 (5 words) address .data and
            # .rodata at other offsets (see below). The original emits the set data's three
            # accessors and fn_8017D810 after EnemySetFunc's and EnemyTemplate's fn_8017D788 copies,
            # with the thunks; this build emits them before both. Data: the original's .rodata
            # starts with 0x28 zero bytes that nothing here produces, and puts fn_8017D810's strings
            # (the WaitActMoveType labels and its four entry names) after the type names, where this
            # build has the labels before the AppearType labels and the four names before
            # "std::exception"; its .data has the WaitActMoveType label table after the vtables
            # (here before the AppearType table), and fn_8017D810's .sbss counter and .bss buffer
            # follow fn_8017B8F4's (here they come first). So relocations name the same objects at
            # other section offsets (this build minus the original): in .sdata the 202 pointers to
            # the type records and s_name (+0x20, after the four extra records) and the 3 base-list
            # pointers to TNumEdit's record (+0x8); in .data the 23 to the base lists, EggPawn's
            # vtable and lbl_8052BF5C (+0x10), the 8 to the vtables of EggPawnBase and EnemyTemplate
            # (+0x48), fn_8017D810's 2 to the WaitActMoveType label table (-0x13A8) and 2 to its
            # jump table (-0x604); in .rodata the 66 to the 23 entry names of lbl_8052BF5C,
            # "EGG_PAWN", the 29 type names, the 11 labels of the AppearType, Weapon and ActionType
            # tables and fn_8017BA5C's string (+0x44), the 13 to the tables
            # lbl_804C616C-lbl_804C62C4 and the CharaColliBase and TNumEdit type names (-0x28),
            # std::exception's record's 1 to its name (+0x88) and the label table's 4 to the
            # WaitActMoveType labels (-0x4C8); fn_8017D810's 16 to its .bss buffer (+0x4C) and 13 to
            # its .sbss static and guard (-0x8), and fn_8017B8F4's 4 to its .bss buffer (+0x14C) and
            # 5 to its .sbss static and guard (+0x8).
            Object(NonMatching, "Game/EggPawn.cpp", cflags=cflags_game_cpp),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (the weak Fn8040Vector3::operator= copy, the weak copy
            # of EnemyBaseAI's fn_8017C680, the shared states' weak instance statics and the weak
            # guard and flags of EnemyStatFunc's fn_8017B83C): 30 of the 36 functions have identical
            # instructions (four of them refer to .bss records at other offsets, see below);
            # .rodata, .data and .sdata have the original's bytes and relocations up to the
            # original's trailing alignment padding, and .sdata2 too, apart from its flags (writable
            # here, read-only in the original) and 7 bytes of padding. Five functions differ in the
            # code (a sixth, fn_8019D4D8, only in .bss offsets): seven times the original stores one
            # float at 0x6C and 0x70 of the AI through a single load of m_ai (this build loads it
            # again for the second store), and five times, in the three Update functions, it
            # computes field_0x6C < 0.0f into a byte (li 0, li 1 when below zero, clrlwi.) before
            # branching (this build branches on the comparison). Update of WeaponAttack (USA
            # 0x8017DBD0), TukiAttack (0x8017DEBC) and DashAttack (0x8017E234) is 0x234, 0x278 and
            # 0x1F8 bytes (original 0x240, 0x290, 0x210), Enter of TukiAttack (0x8017E154) and
            # DashAttack (0x8017E444) 0xE0 (0xDC). The .bss (destructor records) is 0x180 bytes
            # (original 0x1C8): only the 12 slots at its end are filled with placeholders, so the 5
            # unidentified slots before ReturnHome's record and the 1 before the three attack
            # states' records are missing. The four walker states' records sit 0x3C lower
            # (ReturnHome's at 0x90, original 0xCC), so fn_8019D4D8 adds other offsets to its .bss
            # base (5 words) and fn_8019D428 addresses other records; the three attack states'
            # records sit 0x48 lower (from 0xCC, original 0x114), which their accessors address. The
            # same holds in Japan and PAL.
            Object(NonMatching, "Game/EggPawnAI.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x80180A34-0x8018192C (46
            # functions) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2. Normal builds
            # link the original object. Compared with it, setting aside the definitions only this
            # build has (weak copies of TEnemyAIState's destructor, vtable and slot 0x1C function,
            # the Fn8040Vector3 copy constructor, EnemyStatFunc's fn_8017B61C and fn_8017B700,
            # EnemySetFunc's fn_8017D788, EnemyBaseAI's fn_8017C680,
            # boost::shared_ptr<Unk802CD448>'s destructor and boost::detail's shared_count
            # destructor and sp_counted_base destructor, release, destruct and vtable, with the
            # latter's local type information and name; the guard and flags of EnemyStatFunc's
            # fn_8017B83C; the guard and instance statics of the twelve EnemyBaseAI states; the
            # destructor records of those twelve states, to which nothing in the object refers; and
            # the slot function's 5-byte "none" literal at the end of .sdata2): 42 of the 46
            # functions have identical instructions; .rodata has the original's bytes and
            # relocations up to its 4 bytes of trailing padding, .data and .sdata have them in full,
            # with relocation targets compared by symbol (in .data the excluded sp_counted_base and
            # TEnemyAIState vtables sit before the states' type records and vtables), and .sdata2
            # too, apart from its 4 bytes of trailing padding and its flags (writable here,
            # read-only in the original). Four functions differ where the original stores one float
            # at 0x6C and 0x70 of the AI through a single load of m_ai (this build loads it again
            # for the second store) or computes field_0x6C < 0.0f into a byte (li 0, li 1 when below
            # zero, clrlwi.) before branching (this build branches on the comparison): this build's
            # Enter of Caution (0x80180FC8) and ResistVacuum (0x801810F8) is 0x18 and 0xC8 bytes
            # against the original's 0x14 and 0xC4 (6 and 9 raw differing words), its Update of
            # Caution (0x80180E84) and ResistVacuum (0x80181068) 0x88 and 0x80 against the
            # original's 0x98 and 0x90 (17 each). The original lays out the four states' guards,
            # instances and destructor records after WaitFloating's and MoveOnPath's in the order
            # ResistVacuum, Caution, Attack, DeadToAirWing; this build has them after the excluded
            # statics and records in the order ResistVacuum, DeadToAirWing, Attack, Caution, so the
            # Instance() functions, whose instructions are identical, address other slots:
            # ResistVacuum's (0x80181640) .sbss+0xB0, .sbss+0xB4 and .bss+0xA8 (original .sbss+0x18,
            # .sbss+0x1C and .bss+0x18), Caution's (0x80180D7C) .sbss+0xD4, .sbss+0xD8 and .bss+0xCC
            # (original .sbss+0x24, .sbss+0x28 and .bss+0x24), Attack's (0x80180F1C) .sbss+0xC8,
            # .sbss+0xCC and .bss+0xC0 (original .sbss+0x30, .sbss+0x34 and .bss+0x30) and
            # DeadToAirWing's (0x8018131C) .sbss+0xBC, .sbss+0xC0 and .bss+0xB4 (original
            # .sbss+0x3C, .sbss+0x40 and .bss+0x3C). With the twelve excluded states' statics and
            # records first in .bss and .sbss and the excluded vtables before the states' data,
            # other relocations name the same objects at other section offsets:
            # BkWingLargeAI::fn_8019D428 (0x80181430) addresses WaitFloating's and MoveOnPath's
            # guards, instances and records at .sbss+0x90 to .sbss+0xA0, .bss+0x90 and .bss+0x9C
            # (original .sbss+0x0 to .sbss+0x10, .bss+0x0 and .bss+0xC); the four states'
            # constructors and destructors address their vtables at .data+0x47C, .data+0x4A8,
            # .data+0x4D4 and .data+0x500 (original .data+0x444, .data+0x470, .data+0x49C and
            # .data+0x4C8; DeadToAirWing, Attack, Caution, ResistVacuum); their type information in
            # .sdata, like TEnemyAIState's, addresses their names in .rodata 0x20 bytes higher and
            # their type records at .data+0x470, .data+0x49C, .data+0x4C8 and .data+0x4F4 (original
            # .data+0x438, .data+0x464, .data+0x490 and .data+0x4BC), while those type records and
            # the four vtables address the type information 8 bytes higher in .sdata, after the
            # excluded sp_counted_base type information. FlyerCommonAI's destructor (0x80180A8C),
            # whose instructions are identical, addresses EnemyBaseAI's vtable as
            # __vt__11EnemyBaseAI, which symbols.txt leaves unnamed (lbl_8053A5D0). The same holds
            # in Japan (GUPJ8P) and PAL (GUPP8P).
            Object(NonMatching, "Game/BkWingLargeAI.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8018192C-0x8018252C (30
            # functions) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2. Normal builds
            # link the original object. Compared with it, setting aside the definitions only this
            # build has (weak copies of FlyerCommonAI's and its WaitFloating state's destructors,
            # TEnemyAIState's destructor, vtable and slot 0x1C function, Fn8040Vector3's assignment
            # and its product with a float, Enemy's fn_8017DE10, EnemyStatFunc's fn_8017B61C and
            # fn_8017B700 and EnemyBaseAI's fn_8017C680; the guard and flags of EnemyStatFunc's
            # fn_8017B83C; the guard and instance statics of the fourteen header-declared states;
            # the destructor records of thirteen of them, all but WaitFloating's, to which nothing
            # in the object refers; and the slot function's 5-byte "none" literal at the end of
            # .sdata2): 28 of the 30 functions have identical instructions; .rodata has the
            # original's bytes and relocations up to its 1 byte of trailing padding, .data up to its
            # 4 bytes of trailing padding (the excluded TEnemyAIState vtable sits before the states'
            # type records and vtables), .sdata in full and .sdata2 too, apart from its flags
            # (writable here, read-only in the original). Two functions differ: Attack::Enter
            # (0x80181F44) and Attack::Update (0x80181B48) store 3.0f at 0x6C and 0x70 of the AI
            # through a single load of m_ai, where this build loads it again for the second store,
            # and Attack::Update twice computes field_0x6C < 0.0f into a byte (li 0, li 1 when below
            # zero, clrlwi.) before branching, where this build branches on the comparison. This
            # build's Attack::Enter is 0xF4 bytes against the original's 0xF0 (11 raw differing
            # words) and its Attack::Update 0x3A0 against the original's 0x3BC (188). The original
            # lays out the Caution state's guard, instance and destructor record first of the three,
            # after WaitFloating's record, then the Attack state's and the MoveOnPath state's; this
            # build has them after the excluded statics and records in the order MoveOnPath, Attack,
            # Caution. Caution's Instance() (0x80181A08) addresses .sbss+0xC8, .sbss+0xCC and
            # .bss+0xC0 (original .sbss+0x0, .sbss+0x4 and .bss+0xC), Attack's (0x801820B8)
            # .sbss+0xBC, .sbss+0xC0 and .bss+0xB4 (original .sbss+0xC, .sbss+0x10 and .bss+0x18)
            # and MoveOnPath's (0x801822B0) .sbss+0xB0, .sbss+0xB4 and .bss+0xA8 (original
            # .sbss+0x18, .sbss+0x1C and .bss+0x24); their instructions are identical. With the
            # excluded definitions first in .bss and the excluded vtable before the states' data,
            # other relocations name the same objects at other section offsets:
            # BkWingSmallAI::fn_8019D428 (0x8018221C) addresses WaitFloating's record at .bss+0x90
            # (original .bss+0x0); the three states' constructors and destructors address their
            # vtables at .data+0x464, .data+0x490 and .data+0x4BC (original .data+0x444, .data+0x470
            # and .data+0x49C, MoveOnPath, Attack, Caution); and their type information in .sdata
            # addresses their type records at .data+0x458, .data+0x484 and .data+0x4B0 (original
            # .data+0x438, .data+0x464 and .data+0x490). The same holds in Japan (GUPJ8P) and PAL
            # (GUPP8P).
            Object(NonMatching, "Game/BkWingSmallAI.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8018252C-0x801838FC (54
            # functions) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2. Normal builds
            # link the original object. Compared with it, setting aside the definitions only this
            # build has (weak copies of TEnemyAIState's destructor, vtable and slot 0x1C function,
            # Fn8040Vector3's copy constructor and assignment, Enemy's fn_8017DE10, EnemyStatFunc's
            # fn_8017B61C, fn_8017B700 and fn_8017B718, EnemyParaFunc's fn_8017E14C, EnemyDispFunc's
            # fn_8017CC74, EnemySetFunc's fn_80180BE4 and EnemyBaseAI's fn_8017C680; the guard and
            # flags of EnemyStatFunc's fn_8017B83C; the guard and instance statics of the twelve
            # EnemyBaseAI states and their destructor records, to which nothing in the object
            # refers; and the slot function's 5-byte "none" literal at the end of .sdata2): 43 of
            # the 54 functions have identical instructions; .rodata has the original's bytes and
            # relocations up to its 3 bytes of trailing padding, .data and .sdata have them in full,
            # with relocation targets compared by symbol (the excluded TEnemyAIState vtable sits
            # before the states' type records and vtables), and .sdata2 too, apart from its 4 bytes
            # of trailing padding and its flags (writable here, read-only in the original). Two of
            # the DOL's copies are missing: BkWormBase::fn_801832F8 (0x801832F8), which the
            # original's WaitAppear::Enter (0x80183238) calls out of line for the timer value and
            # this build expands, and fn_8018346C (0x8018346C), which Enemy.h declares out of line:
            # fn_80183300 calls it as an external symbol, which the recorded map resolves only from
            # the original BkWormAI object, so a link that replaces that object with this one still
            # needs a definition of it. Six functions differ only where the original stores one
            # float at 0x6C and 0x70 of the AI through a single load of m_ai (this build loads it
            # again for the second store) or computes field_0x6C < 0.0f into a byte (li 0, li 1 when
            # below zero, clrlwi.) before branching (this build branches on the comparison): this
            # build's Enter of Move (0x80182844), AfterAttack (0x80182B08) and WaitStanding
            # (0x80182D90) is 0xC4, 0x8C and 0x8C bytes against the original's 0xC0, 0x88 and 0x88
            # (35, 24 and 24 raw differing words), its Update of AfterAttack (0x80182908) and
            # WaitStanding (0x80182D08) 0x98 and 0x78 against 0xA8 and 0x88 (27 and 20), and its
            # WaitAppear::Update (0x80183078) 0xF8 against 0x114 (47). Appear::Enter (0x80182F48)
            # and WaitAppear::Enter load the state's AI pointer once for their first three status
            # calls in the original and once per call here, and Appear::Enter loads the 1 it stores
            # in m_enabled into r30 before the display call, where the original loads it into r4
            # after the call: this build's Appear::Enter is 0x134 bytes against 0x12C (61 raw
            # differing words) and its WaitAppear::Enter 0xC8 against 0xC0 (38), which also stores
            # the timer through two loads of m_ai and has no call to the missing copy. Move::Update
            # (0x801825B0) computes the address of the enemy's field_0x6C before the call to
            # fn_8017C690 in the original and after it here (3 raw differing words). The original
            # lays out the six states' guards, instances and destructor records in class order
            # (WaitAppear, Appear, WaitStanding, Attack, AfterAttack, Move); this build has them
            # after the excluded statics and records in the order of the Instance() definitions
            # (Appear, WaitStanding, AfterAttack, Move, Attack, WaitAppear), so the six Instance()
            # functions, whose instructions are identical, address other slots: WaitAppear's
            # (0x80182790) .sbss+0xD4, .sbss+0xD8 and .bss+0xCC (original .sbss+0x0, .sbss+0x4 and
            # .bss+0x0), Appear's (0x8018318C) .sbss+0x98, .sbss+0x9C and .bss+0x90 (original
            # .sbss+0xC, .sbss+0x10 and .bss+0xC), WaitStanding's (0x80182E9C) .sbss+0xA4,
            # .sbss+0xA8 and .bss+0x9C (original .sbss+0x18, .sbss+0x1C and .bss+0x18), Attack's
            # (0x801829B0) .sbss+0xC8, .sbss+0xCC and .bss+0xC0 (original .sbss+0x24, .sbss+0x28 and
            # .bss+0x24), AfterAttack's (0x80182C14) .sbss+0xB0, .sbss+0xB4 and .bss+0xA8 (original
            # .sbss+0x30, .sbss+0x34 and .bss+0x30) and Move's (0x80182A5C) .sbss+0xBC, .sbss+0xC0
            # and .bss+0xB4 (original .sbss+0x3C, .sbss+0x40 and .bss+0x3C). Because the excluded
            # TEnemyAIState vtable precedes them, the six states' constructors and destructors
            # address their vtables, and their type information in .sdata their type records, 0x20
            # bytes higher in .data. The same holds in Japan (GUPJ8P) and PAL (GUPP8P).
            Object(NonMatching, "Game/BkWormAI.cpp", cflags=cflags_game_cpp),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (10 weak function copies: EnemyBaseAI's fn_8017C680,
            # two Fn8040Vector3 members, Enemy's fn_8017DE10, EnemyStatFunc's slots 0x20 and 0x2C,
            # fn_8000A980, fabsf, and TEnemyAIState's destructor and slot 0x1C function;
            # TEnemyAIState's weak vtable; sqrtf's two constants; the guard and flags of
            # EnemyStatFunc's fn_8017B83C; the guard and instance statics of the twelve EnemyBaseAI
            # states and the destructor records of eleven of them in .bss (all but GoHome's); and
            # the .sdata2 literal that only the excluded copy of TEnemyAIState's slot 0x1C function
            # refers to): 59 of the 63 functions both objects define have identical instructions and
            # relocation targets, with relocation targets compared by object; the retained contents
            # of .rodata, .data, .sdata and .sdata2 have the original's bytes and relocations and
            # .bss and .sbss the original's layout. The original's .rodata ends with seven zero
            # bytes of padding (0x2E0 bytes, 0x2D9 here) and its .sdata2 and .sbss with 4 bytes of
            # padding, and this build's .sdata2 is writable where the original's is read-only. Four
            # functions differ where the original stores one float at 0x6C and 0x70 of the AI
            # through a single load of m_ai (this build loads it again for the second store) or
            # computes field_0x6C < 0.0f into a byte (li 0, li 1 when below zero, clrlwi.) before
            # branching (this build branches on the comparison): Update of AttackVacuum (USA
            # 0x8017F238) and Attack (0x8017F6CC, two stores and two tests each) is 0x2D0 and 0x38C
            # bytes (original 0x2E8 and 0x3A4; 155 and 203 differing words), and Enter of
            # AttackVacuum (0x8017F5CC) and Attack (0x8017FA80, one store each) 0xB4 and 0xC0
            # (original 0xB0 and 0xBC; 11 and 9). The copy of EnemyParaFunc's slot 0x4C (0x8017EE98)
            # follows AppearHome's Enter instead of preceding its Exit, and the copy of
            # EnemyStatFunc's slot 0x34 (0x801801A4, 8 bytes) is missing; none of the file's
            # functions in the DOL calls slot 0x34. The same holds in Japan (GUPJ8P) and PAL
            # (GUPP8P).
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). The original calls each state's Instance() out of line, emits its
            # copy after its first caller in the emitted order (for example 0x8017F0AC after
            # GoHome's Update at 0x8017EFC0, USA) and emits each constructor at its definition,
            # after its SetOwner (Caution's at 0x80180A10). With Instance() defined in the class,
            # that needs the constructors to be auto-inline candidates: under -inline noauto, plain
            # constructors let every Instance() defined in the class be expanded into its callers.
            # Revisit if the original's flags are found.
            Object(
                NonMatching,
                "Game/BkSoldierAI.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (weak copies of the destructors of FlyerCommonAI,
            # EnemyBaseAI, TEnemyAIState and the two states, TEnemyAIState's vtable and slot 0x1C
            # function, two Fn8040Vector3 constructors, std::sin, Enemy.h's fn_80181F0C,
            # EnemyStatFunc::fn_8017B61C, EnemySetFunc::fn_80180BE4, EnemyDispFunc::fn_801834D4 and
            # sqrtf's two constants, the weak copy of EnemyBaseAI's fn_8017C680, the weak guard and
            # flags of EnemyStatFunc's fn_8017B83C, and the guard and instance statics and
            # destructor records of the fourteen header-declared states, to which nothing in the
            # object refers): 17 of the 20 functions have identical instructions and three differ;
            # .rodata, .data and .sdata have the original's bytes and relocations, with relocation
            # targets compared by symbol, and .sdata2 too, apart from its flags (writable here,
            # read-only in the original) and the excluded slot function's 5-byte "none" literal at
            # its end, where the original has 4 bytes of padding. This build emits FlyerCommonBase's
            # weak fn_80183AD4 before fn_80183A5C, where the original has it after fn_80183ACC.
            # MoveOnPath's Update (USA 0x80183910) is 0x14C bytes against 0x148 (55 raw differing
            # words): the original stores fn_80183A5C's result at field_0x6C and field_0x70 through
            # one load of m_ai, where this build loads m_ai again for the second store; that one
            # extra word is the only instruction difference. MoveOnPath's Enter (0x80183AD8) is 0xA8
            # bytes against 0xA0 (11): the original stores 1.0f at field_0x2F8 and field_0x2FC of
            # field_0x74 through one load of that pointer, where this build loads m_ai and
            # field_0x74 again for the second store.
            # WaitFloating's Update (0x80183B7C) is 0x338 bytes against 0x330 (132): after storing
            # the stepped offset at field_0x7C the original compares the value it stored with
            # field_0x74's field_0x2DC without loading the value or m_ai again (it loads m_ai only
            # before storing the direction flag), where this build loads m_ai and the stored value
            # again before the comparison and reuses that pointer for the flag store; in the two
            # side cases it loads the rotation's y as soon as fn_80183EAC returns, before the vector
            # constructor call, where this build keeps the returned pointer in r30 (so it also saves
            # r30) and loads y afterwards; this build keeps the frame time in f31, the original in
            # f30; and the two multiplications (0x80183CA4 by the frame time, 0x80183D70 by the
            # width) take their operands in the opposite order. Because the excluded sqrtf constants
            # come first in .sdata2 (0x10 bytes) and the excluded TEnemyAIState vtable (0x20 bytes)
            # precedes the two states' type records and vtables in .data, every relocation to a
            # .sdata2 literal addresses it 0x10 bytes higher than in the original and every
            # relocation to those type records and vtables 0x20 bytes higher. Outside the three
            # differing functions these are: fn_80183A5C (0x80183A5C), fn_80183EB4 (0x80183EB4),
            # WaitFloating's Enter (0x80183EBC) and FlyerCommonAI's constructor (0x80183FC4) address
            # their literals at .sdata2+0x18, +0x38, +0x18 and +0x18 (original +0x8, +0x28, +0x8 and
            # +0x8); the type information of Enemy in .sdata addresses its name at .sdata2+0x10
            # (original +0x0); the two states' constructors (0x801840A0, 0x80184110) address their
            # vtables at .data+0x384 and .data+0x3B0 (original .data+0x364 and .data+0x390); and
            # their type information in .sdata addresses their type records at .data+0x378 and
            # .data+0x3A4 (original .data+0x358 and .data+0x384). The same holds in Japan and PAL.
            Object(NonMatching, "Game/FlyerCommonAI.cpp", cflags=cflags_game_cpp),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (weak copies of the guard and instance statics of the
            # fourteen header-declared states, of FlyerCommonAI's and its two states' destructors
            # and of TEnemyAIState's destructor, vtable and slot 0x1C function, the Fn8040Vector3
            # copy constructor, EnemyBaseAI's fn_8017C680, the guard and flags of EnemyStatFunc's
            # fn_8017B83C, and the twelve EnemyBaseAI states' destructor records; nothing in the
            # object refers to the twelve states' statics or records): 15 of the 19 functions have
            # identical instructions; .rodata has the original's bytes and relocations up to the
            # original's 3 bytes of trailing padding, .data and .sdata have them in full, with
            # relocation targets compared by symbol (in .data the excluded TEnemyAIState vtable sits
            # before the Attack and Caution states' type records and vtables), and .sdata2 too,
            # apart from its flags (writable here, read-only in the original) and the excluded slot
            # function's 5-byte "none" literal at its end. Four functions differ where the original
            # stores one float at 0x6C and 0x70 of the AI through a single load of m_ai (this build
            # loads it again for the second store) or computes field_0x6C < 0.0f into a byte (li 0,
            # li 1 when below zero, clrlwi.) before branching (this build branches on the
            # comparison): Enter of Caution (USA 0x80184514) and Attack (0x8018437C) is 0x18 and
            # 0x54 bytes (original 0x14, 0x50), Update of Caution (0x801843D0) and Attack
            # (0x801841C0) 0x88 and 0x100 (original 0x98, 0x110). The original lays out the Caution
            # state's guard, instance and destructor record before the Attack state's; this build
            # has them the other way round, so the two states' Instance() functions (0x801842D0,
            # 0x80184468) address each other's slots. Because the excluded definitions come first in
            # .bss (the twelve records, 0x90 bytes) and .sbss and the excluded vtable (0x20 bytes)
            # precedes the states' data, some relocations name the same objects at other section
            # offsets: GunBeetleAI::fn_8019D428 (0x80184560), whose instructions are identical,
            # addresses WaitFloating's and MoveOnPath's destructor records at .bss+0x90 and
            # .bss+0x9C (original .bss+0x0 and .bss+0xC), and Attack::Update addresses
            # WaitFloating's record at .bss+0x90; Caution's Instance() addresses its own slots at
            # .sbss+0xBC, .sbss+0xC0 and .bss+0xB4 (original .sbss+0x0, .sbss+0x4, .bss+0x18) and
            # Attack's at .sbss+0xB0, .sbss+0xB4 and .bss+0xA8 (original .sbss+0xC, .sbss+0x10,
            # .bss+0x24); the two states' constructors (0x80184700, 0x80184770) and destructors
            # (0x801844B8, 0x80184320) address their vtables at .data+0x464 and .data+0x490
            # (original .data+0x444 and .data+0x470), and their type information in .sdata addresses
            # their type records at .data+0x458 and .data+0x484 (original .data+0x438 and
            # .data+0x464). The same holds in Japan and PAL.
            Object(NonMatching, "Game/GunBeetleAI.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x80184794-0x80185F50 (42
            # functions) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2. Normal builds
            # link the original object. Compared with it, setting aside the definitions only this
            # build has (weak copies of the destructors of EnemyBaseAI, TEnemyAIState and
            # EnemyBaseAI's GoHome state, TEnemyAIState's vtable and slot 0x1C function,
            # Fn8040Vector3's copy constructor, three-float constructor and assignment, std::sin,
            # Enemy's fn_8017DE10 and Enemy.h's fn_8017C3B0, fn_80183EAC and fn_80181F0C,
            # EnemyParaFunc's fn_80181F04, EnemyStatFunc's
            # fn_8017B61C and fn_8017B700 and EnemyBaseAI's fn_8017C680; the guard and flags of
            # EnemyStatFunc's fn_8017B83C; the guard and instance statics of the twelve EnemyBaseAI
            # states; the destructor records of ten of them, all but the Wait and GoHome states', to
            # which nothing in the object refers; sqrtf's two constants at the start of .sdata2 and
            # the slot function's 5-byte "none" literal at its end): 38 of the 42 functions have
            # identical instructions; .rodata has the original's bytes and relocations up to its 4
            # bytes of trailing padding, .data up to its 4 bytes of trailing padding, with
            # relocation targets compared by symbol (the excluded TEnemyAIState vtable sits before
            # the states' type records and vtables), and .sdata and .sdata2 have them in full, apart
            # from .sdata2's flags (writable here, read-only in the original). Three functions
            # differ where the original stores one float at 0x6C and 0x70 of the AI through a single
            # load of m_ai (this build loads it again for the second store) or computes field_0x6C <
            # 0.0f into a byte (li 0, li 1 when below zero, clrlwi.) before branching (this build
            # branches on the comparison): this build's HoverAttack::Enter (0x80184C44) is 0x34
            # bytes against the original's 0x30 (5 raw differing words), its HoverAttack::Update
            # (0x801847A8) 0x470 against 0x478 (212) and its GunAttack::Update (0x80184C88) 0x2D8
            # against 0x2E4 (85). WaitHovering::Update (0x80185244) differs in 6 raw words: the
            # original loads the y component of the rotation that fn_80183EAC returns right after
            # that call, before the vector constructor call, where this build keeps the returned
            # pointer in r30 and loads y afterwards (so it also saves and restores r30). The
            # original lays out its five states' guards, instances and destructor records in the
            # order WaitCrouching, WaitHovering, WaitActAttack, GunAttack, HoverAttack, after the
            # Wait and GoHome states' records; this build has them after the excluded statics and
            # records in the order WaitCrouching, WaitActAttack, WaitHovering, HoverAttack,
            # GunAttack, so the Instance() functions, whose instructions are identical, address
            # other slots: WaitCrouching's (0x80185B7C) .sbss+0x98, .sbss+0x9C and .bss+0x90
            # (original .sbss+0x0, .sbss+0x4 and .bss+0x18), WaitHovering's (0x80185950) .sbss+0xB0,
            # .sbss+0xB4 and .bss+0xA8 (original .sbss+0xC, .sbss+0x10 and .bss+0x24),
            # WaitActAttack's (0x80185AD0) .sbss+0xA4, .sbss+0xA8 and .bss+0x9C (original
            # .sbss+0x18, .sbss+0x1C and .bss+0x30), GunAttack's (0x80185714) .sbss+0xC8, .sbss+0xCC
            # and .bss+0xC0 (original .sbss+0x24, .sbss+0x28 and .bss+0x3C) and HoverAttack's
            # (0x801857C0) .sbss+0xBC, .sbss+0xC0 and .bss+0xB4 (original .sbss+0x30, .sbss+0x34 and
            # .bss+0x48). With excluded definitions ahead of them (four records before the Wait
            # state's record, six before the GoHome state's, sqrtf's constants at the start of
            # .sdata2 and the TEnemyAIState vtable before the states' data), other relocations name
            # the same objects at other section offsets: GunBigfootAI::fn_8019D428 (0x8018586C) and
            # fn_8019D4D8 (0x801859FC) address the Wait and GoHome states' records at .bss+0x30 and
            # .bss+0x54 (original .bss+0x0 and .bss+0xC); the five states' constructors and
            # destructors address their vtables, and their type information in .sdata their type
            # records, 0x20 bytes higher in .data; Enemy's type information addresses its name, and
            # GunBigfootAI's constructor (0x80185C84), WaitActAttack::Update (0x80184FB0) and the
            # four differing functions their literals, 0x10 bytes higher in .sdata2. fn_8019D4D8's
            # GoHome record names this build's excluded copy of that state's destructor where the
            # original names the DOL's (fn_8017FD94), and GunBigfootAI's destructor (0x80185C28),
            # whose instructions are identical, addresses EnemyBaseAI's vtable as
            # __vt__11EnemyBaseAI, which symbols.txt leaves unnamed (lbl_8053A5D0). The same holds
            # in Japan (GUPJ8P) and PAL (GUPP8P).
            Object(NonMatching, "Game/GunBigfootAI.cpp", cflags=cflags_game_cpp),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (weak copies of the shared states' instance statics
            # and of three of their destructors, TEnemyAIState's destructor, vtable and slot 0x1C
            # function, Fn8040Vector3::operator=, three Enemy and EnemyStatFunc members,
            # EnemySetFunc's fn_80180BE4, EnemyDispFunc's fn_801834D4,
            # EnemyBaseAI's fn_8017C680 and the guard and flags of EnemyStatFunc's fn_8017B83C): 14
            # of the 15 functions have identical instructions (three of them refer to records at
            # other offsets, see below); .rodata, .data and .sdata have the original's bytes and
            # relocations up to the original's trailing alignment padding, and .sdata2 too, apart
            # from its flags (writable here, read-only in the original) and its end: where the
            # original has 4 bytes of padding, this build places the excluded slot function's 5-byte
            # "none" literal. The .bss (destructor records) is 0x168 bytes (original 0x1B0): only
            # the 12 slots at its end are filled with placeholders, so 3 unidentified slots before
            # EnemyBaseAI Caution's record, 2 between it and ReturnHome's and 1 between Moving's and
            # WeaponAttack's are missing. Caution's record sits 0x24 lower (0x48, original 0x6C),
            # which fn_8019D278 addresses; ReturnHome's, Standing's and Moving's records sit 0x3C
            # lower (ReturnHome's at 0x90, original 0xCC), so fn_8019D4D8 adds other offsets to its
            # .bss base (4 words) and fn_8019D428 addresses Standing's and Moving's records at 0xA8
            # and 0xB4 (original 0xE4 and 0xF0); WeaponAttack's record sits 0x48 lower (0xCC,
            # original 0x114), and its guard and instance sit at 0xD4 and 0xD8 of .sbss (original
            # 0x0 and 0x4) after the shared states' weak statics, which its accessor addresses. The
            # same holds in Japan and PAL.
            Object(NonMatching, "Game/GunRobotAI.cpp", cflags=cflags_game_cpp),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (21 weak function copies: the destructors of
            # SoldierCommonAI, TEnemyAIState and SoldierCommonAI's two states, TEnemyAIState's slot
            # 0x1C function, EnemyBaseAI's fn_8017C680, two Fn8040Vector3 members, four members each
            # of EnemyStatFunc and EnemyParaFunc, EnemyDispFunc's slot 0x3C, EnemySetFunc's slot
            # 0x10, Enemy's fn_8017DE10, fn_8000A980 and fabsf; the weak vtables of SoldierCommonAI
            # and TEnemyAIState; sqrtf's two constants; the guard and flags of EnemyStatFunc's
            # fn_8017B83C; the guard and instance statics of the fourteen header-declared states and
            # the destructor records of the twelve EnemyBaseAI states in .bss; and the .sdata2
            # literal that only the excluded copy of TEnemyAIState's slot 0x1C function refers to):
            # 71 of the 76 functions have identical instructions and relocation targets, with
            # relocation targets compared by object, and the function order is the original's; the
            # retained contents of .rodata, .data, .sdata and .sdata2 have the original's bytes and
            # relocations and .bss and .sbss the original's layout. The original's .rodata ends with
            # one zero byte of padding (0x3B8 bytes, 0x3B7 here) and its .bss and .sbss with 4 bytes
            # of padding, and this build's .sdata2 is writable where the original's is read-only.
            # Five functions differ where the original stores one float at 0x6C and 0x70 of the AI
            # through a single load of m_ai (this build loads it again for the second store) or
            # computes field_0x6C < 0.0f into a byte (li 0, li 1 when below zero, clrlwi.) before
            # branching (this build branches on the comparison): Update of Attack (USA 0x80186B1C,
            # two stores and two tests), Thanks (0x801875F4) and Hinshi (0x80187960, one of each) is
            # 0x31C, 0x210 and 0x98 bytes (original 0x334, 0x21C and 0xA4; 175, 63 and 24 differing
            # words), and Enter of Attack (0x80186EFC) and Hinshi (0x80187A04, one store each) 0xC0
            # and 0x108 (original 0xBC and 0x104; 9 and 7). The same holds in Japan (GUPJ8P) and PAL
            # (GUPP8P).
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). The original calls each of its nine states' Instance() out of
            # line, emits the copies of the eight this source defines in the class after the first
            # caller in the emitted order, which is the reverse of the definition order (for example
            # 0x8018699C after GoHome's Update at 0x801868B0, USA) and emits each constructor at its
            # definition, after its SetOwner (Caution's at 0x80188630). With Instance() defined in
            # the class, that needs the constructors to be auto-inline candidates: under -inline
            # noauto, plain constructors let every Instance() defined in the class be expanded into
            # its callers. Revisit if the original's flags are found.
            Object(
                NonMatching,
                "Game/GunSoldierAI.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            # Normal builds link the original object. Compared with it, setting aside the
            # definitions only this build has (19 weak function copies: the destructors of
            # SoldierCommonAI, EnemyBaseAI, TEnemyAIState and the two states, TEnemyAIState's slot
            # 0x1C function, EnemyBaseAI's fn_8017C680, two Fn8040Vector3 members, two members each
            # of EnemyStatFunc and EnemyParaFunc, EnemyDispFunc's slot 0x3C, Enemy's fn_8017DE10,
            # the inline helper fn_8017C3B0, fn_8000A950, fn_8000A980 and fabsf; the weak vtables of
            # SoldierCommonAI and TEnemyAIState; sqrtf's two constants; the guard and flags of
            # EnemyStatFunc's fn_8017B83C; the guard and instance statics of the fourteen
            # header-declared states and their destructor records in .bss; and the .sdata2 literals
            # that only the excluded copies of TEnemyAIState's slot 0x1C function and fn_8000A950
            # refer to): 13 of the 15 functions have identical instructions and relocation targets,
            # with relocation targets compared by object; .rodata, .data, .sdata and .sdata2 have
            # the original's bytes and relocations, .sdata2 apart from its flags (writable here,
            # read-only in the original), and the original's .rodata ends with 3 bytes of padding.
            # This build emits the copy of EnemyDispFunc's slot 0x30 (USA 0x80188E0C) before
            # fn_80188DF4 and fn_80188E04, where the original has it after them. Update of
            # WaitAction_Standing (0x80188F54) is 0x2D8 bytes against 0x2EC (130 differing words)
            # and Update of WaitAction_Moving (0x801887E4) 0x5F8 against 0x610 (255): the original
            # stores one float at 0x6C and 0x70 of the AI through a single load of m_ai (three times
            # in Standing, twice in Moving; this build loads m_ai again for the second store) and
            # computes field_0x6C < 0.0f into a byte (li 0, li 1 when below zero, clrlwi.) before
            # branching (twice in each; this build branches on the comparison). The same holds in
            # Japan (GUPJ8P) and PAL (GUPP8P).
            Object(NonMatching, "Game/SoldierCommonAI.cpp", cflags=cflags_game_cpp),
            # Matches once the 125 definitions the linker discards are set aside: 70 weak function
            # copies (among them the destructors of EnemyFlyerCommon, FlyerCommonAI and
            # BkWingSmallAI, UnkFlyerSetData_801907A8's constructor and boost's shared pointer and
            # count members), the weak vtables of EnemyFlyerCommon and
            # boost::detail::sp_counted_base with the latter's type record and name, the guards and
            # objects of 15 function-local statics in .sbss and 14 local records in .bss (no
            # relocation in the object refers to either), and the 7 .sdata2 literals that only the
            # discarded copies of FlyerCommonBase::fn_80183EB4, EnemyStatusCommon::fn_8017B8D4 and
            # that constructor load. The original's .rodata ends with 6 bytes of alignment padding
            # and its .data and .sdata with 4; its .sdata2 is allocatable only (A) where this
            # build's is writable (WA).
            Object(Matching, "Game/BkWingSmall.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x80191CF0-0x80193434 (67
            # functions: the static initialiser at 0x80193314 and 29 adjustment thunks among them)
            # with its .ctors, .rodata, .data, .bss, .sdata, .sbss and .sdata2. Relocatable
            # comparison: all 67 functions have identical instructions and relocation targets. Data
            # by contents, with the linker-discarded copies set aside: .rodata has the BkWormBase
            # type name before the model tables, where this build places it among the other type
            # names. The compiled .sdata2 section is writable (WA) where the original's is
            # allocatable only (A). Linked from source as a diagnostic (normal builds link the
            # original object), the USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P) DOLs differ in 203
            # words each, all in this file's ranges: 2 in .text (the loads of two tables that the
            # type name moves), 162 in .rodata (the type name and the tables and strings after it),
            # 13 in .data and 26 in .sdata (pointers to those strings).
            Object(NonMatching, "Game/BkWorm.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x80193434-0x80193A0C (9
            # functions, the last three destructor thunks) with its .rodata, .data, .sdata and
            # .sdata2. Relocatable comparison in USA, setting aside the 79 definitions only this
            # build has (71 weak function copies, among them the five slot functions that
            # FlyerCommonBase.h defines in the class and the enemy component classes' inline members
            # that EnemyFlyerCommon's vtable refers to, the weak vtables of EnemyFlyerCommon and
            # boost::detail::sp_counted_base with the latter's type record and name, the guard and
            # flags of EnemyStatFunc's fn_8017B83C, and the 20.0f and 0.5f literals of fn_80183EB4's
            # and EnemyStatusCommon::fn_8017B8D4's copies): 8 functions have identical instructions
            # and relocation targets, and the four data sections have the original's bytes and
            # relocations (the original's .rodata and .sdata2 end with 7 and 4 bytes of alignment
            # padding, and its .sdata2 is read-only where this build's is writable). The type
            # records and local literals are unnamed in symbols.txt, so their symbol names differ;
            # their bytes and relocations are compared by section offset. Because the excluded
            # 20.0f and 0.5f literals sit before the 0.0f literal and between it and 1.0f in
            # .sdata2, fn_80193460 and fn_80193790 address the 0.0f, 1.0f and 0.1f literals at
            # .sdata2+0xC, +0x14 and +0x18 (original +0x8, +0xC and +0x10).
            # fn_80193790 has the original's 90 words, 8 of them different: m_enemy, from which
            # fn_801A6688's position and rotation arguments are computed, is in r5 instead of r4 and
            # the two addresses are computed in the other order (3 words), and the subtraction and
            # multiplication of the attack time use f0, f1 and f2 in another assignment, the
            # multiplication taking field_0x268.field_0x58 as its first operand instead of the
            # difference (5 words). The discarded weak copy of FlyerCommonBase's destructor (57
            # words) differs from the kept one at 0x8019055C (36 words; see FlyerCommonBase.h).
            # Normal builds link the original object.
            Object(NonMatching, "Game/FlyerCommonBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_801989D4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/AttackObject.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x80199968-0x8019A890 (30
            # functions: EnemyWalkerAI and its Caution, WaitAction_Moving, WaitAction_Standing,
            # ReturnHomeDash and ReturnHome states) with its .rodata, .data, .bss, .sdata and
            # .sdata2. Normal builds link the original object. Compared with it, setting aside the
            # 68 definitions only this build has (14 weak function copies: the destructors of
            # EnemyBaseAI, TEnemyAIState and four of the states, TEnemyAIState's slot 0x1C function,
            # EnemyBaseAI's fn_8017C680, Fn8040Vector3::operator= and five Enemy, EnemyStatFunc,
            # EnemyStatusCommon and EnemyParamCommon members; TEnemyAIState's weak vtable; in .sbss
            # the weak guard and instance statics of the seventeen header-declared states and the
            # guard and flags of EnemyStatFunc's fn_8017B83C; and 17 local definitions, the
            # destructor records of sixteen of those states in .bss and the slot function's 5-byte
            # "none" literal in .sdata2, to which nothing kept refers): 26 of the 30 functions have
            # identical instructions and relocation targets; .rodata, .data and .sdata have the
            # original's bytes and relocations, with relocation targets compared by symbol, up to
            # the original's trailing alignment padding (6 bytes in .rodata, 4 in .data), .bss has
            # its size up to 4 bytes of padding, and .sdata2 has its bytes, apart from its flags
            # (writable here, read-only in the original). Four functions differ where the original
            # stores one float at 0x6C and 0x70 of the AI through a single load of m_ai (this build
            # loads it again for the second store; six times) or computes field_0x6C < 0.0f into a
            # byte (li 0, li 1 when below zero, clrlwi.) before branching (this build branches on
            # the comparison; five times), and in WaitAction_Standing's Update the original keeps
            # the switch value field_0x24 in r0 and loads it again after each of the two tests,
            # where this build keeps it in r3: Enter of Caution (0x80199A50) is 0x84 bytes (original
            # 0x80), Update of Caution (0x8019996C) 0xD4 (0xE4), of WaitAction_Standing (0x80199F44)
            # 0x2F0 (0x30C) and of WaitAction_Moving (0x80199AD4) 0x370 (0x388). The same holds in
            # Japan (GUPJ8P) and PAL (GUPP8P).
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). The original keeps the Caution state's Instance() out of line:
            # its weak copy (USA 0x8019A4D8) follows its only caller, EnemyWalkerAI::fn_8019D278,
            # and calls the constructor out of line. Instance() is defined in the class (its guard
            # and instance are weak statics that the DOL keeps from an earlier file). Under -inline
            # noauto it is expanded into fn_8019D278 (0x64 bytes against 0x38) and no copy is
            # emitted; with the constructors as automatic inlining candidates it calls one and is
            # not expanded. Revisit if the original's flags are found.
            Object(
                NonMatching,
                "Game/EnemyWalkerAI.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/Enemy.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8019B500-0x8019FD5C
            # (139 functions: EnemyBaseAI, its twelve states and the objects it keeps at 0x28, 0x38
            # and 0x60) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2. Normal builds link
            # the original object. Compared with it, setting aside the 122 definitions only this
            # build has (66 function copies: 62 weak ones, among them the destructors of
            # EnemyBaseAI, TEnemyAIState and the Wait, GoHome and Caution states, TEnemyAIState's
            # slot 0x1C function, EnemyBaseAI's fn_8017C680, EnemyStatFunc's fn_8017B7D8 and
            # fn_801A7F64, EnemyDispFunc's fn_801834D4 and members of boost's smart pointers
            # and counts, boost::function1, std::exception and boost::bad_weak_ptr, 3 local smart
            # pointer converting constructors and the standalone copy of Unk8019F944's constructor,
            # which the original has expanded in EnemyBaseAI's constructor and has no copy of; the
            # weak vtables of TEnemyAIState, std::exception, boost::bad_weak_ptr and
            # boost::detail::sp_counted_base; in .sbss the weak guard and instance statics of the
            # twelve states and the guard and flags of EnemyStatFunc's fn_8017B83C; and 26 local
            # data definitions to which nothing kept refers: the type information and names of
            # std::exception, boost::bad_weak_ptr, boost::detail::sp_counted_base, CharInfo,
            # Player::PlayerBase and Player::PlayerObject in .data, .rodata and .sdata,
            # std::exception's "exception" string, the boost::bind placeholders _2 to _9 and another
            # 1-byte local in .sbss and the slot function's "none" literal in .sdata2): 129 of the
            # 139 functions have identical instructions and relocation targets; .rodata, .data,
            # .bss, .sdata and .sbss have the original's bytes and relocations, with relocation
            # targets compared by symbol, up to the 4 bytes of trailing alignment padding of the
            # original's .data, and .sdata2 has its bytes up to 4 bytes of padding, apart from its
            # flags (writable here, read-only in the original). This build emits the out-of-line
            # copy of GoHome's Instance() (USA 0x8019BC58) after its only caller, Caution's Update,
            # where the original has it after GoHome's Enter, before the Wait and Guard functions
            # and Caution's Exit and Update. Ten functions differ where the original stores one
            # float at 0x6C and 0x70 of the AI through a single load of m_ai (this build loads it
            # again for the second store; six times) or computes field_0x6C < 0.0f into a byte (li
            # 0, li 1 when below zero, clrlwi.) before branching (this build branches on the
            # comparison; six times), and in WarpWait's Update the original loads the 0.0f literal
            # again after the test, where this build keeps it in f1: Enter of Recover (0x8019B670),
            # Dead (0x8019B874), Guard (0x8019C0B8), Caution (0x8019C3C4) and WarpWait (0x8019C588)
            # is 0x120, 0x9C, 0xD0, 0xB0 and 0x184 bytes (original 0x11C, 0x98, 0xCC, 0xAC, 0x180),
            # Update of the same states (0x8019B578, 0x8019B79C, 0x8019C014, 0x8019C188, 0x8019C518)
            # 0xE8, 0xC8, 0x94, 0x220 and 0x5C (original 0xF8, 0xD8, 0xA4, 0x23C, 0x70). The same
            # holds in Japan (GUPJ8P) and PAL (GUPP8P).
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto). The original keeps the twelve states' in-class Instance() out of
            # line (for example Recover's copy at USA 0x8019CC04 follows its caller, fn_8019CB4C)
            # and expands Unk8019F944's fn_8019F944, fn_8019F9F0 and fn_8019F9FC at their calls in
            # this file, while other files call them. Under -inline noauto Instance() is expanded
            # and the three and Unk8019F944's constructor are called: 89 of the 139 functions are
            # identical and the twelve copies are missing. Revisit if the original's flags are
            # found.
            Object(
                NonMatching,
                "Game/EnemyBaseAI.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/EnemyCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerControlApproach.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerControlBukuu.cpp", cflags=cflags_game_cpp),
            # Player::Controller: all 35 functions have identical instructions and relocation targets
            # in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). The original has the copy of
            # shared_ptr<ControlBase>'s copy constructor (USA 0x8009F358) between fn_8009F29C and
            # fn_8009F398; this build emits it among fn_8009F398's copies, after those of the
            # pointer's assignment, reset, swap and default constructor, so fn_8009F398 and those four
            # copies start 0x40 bytes early. Linked from source as a diagnostic, each DOL differs in
            # 139 words: 113 in this file's range (110 in USA 0x8009F358-0x8009F524 and three branch
            # displacements) and 26 in four functions elsewhere that call the moved copies. Normal
            # builds use the original object.
            Object(NonMatching, "Game/PlayerController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_800A82C8.cpp", cflags=cflags_game_cpp),
            # In USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P), fn_800A871C differs in three of
            # its 26 instruction words: the original adds the scaled index to the singleton
            # pointer and loads at displacement 0x11C (add, lwz), where this build adds 0x11C to
            # the scaled index and uses an indexed load (addi, lwzx), with the scaled index in r4
            # instead of r0. The other three functions are identical, compared with relocation
            # fields masked. The data bytes are identical apart from the trailing alignment
            # padding that the original's .sdata and .sdata2 extents include, and the compiled
            # .sdata2 is writable where the original's is read-only. Normal builds use the
            # original object.
            Object(NonMatching, "Game/fn_800A85B0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerManage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerOption.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowBehavior.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowMotionHand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionContinueAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionDeadAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionEndAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionEventAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionFlashbackAction.cpp", cflags=cflags_game_cpp),
            # NonMatching: 5/6 paired functions match; fn_80204D00 has a 4-word r0/r3 swap
            # at USA 0x80204EC8, 0x80204ECC, 0x80204ED0, 0x80204ED8 (228/232 = 98.28% exact
            # words). Raw object vs. original split: 6 original vs. 73 compiled defined
            # functions (67 dead-stripped helpers); section sizes .text 0xF70 -> 0x1E30,
            # .rodata 0x48 -> 0xD2, .data 0x48 -> 0x9C, .sdata 0x10 -> 0x28, .bss 0x0 -> 0x80,
            # .sbss 0x0 -> 0x14.
            Object(NonMatching, "Game/StageActionGoalAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionInitAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionPauseAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionPlayAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionRestartAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_802062FC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionResult2PAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionSaveAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionShowAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBarrier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBarrierHeatEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBarrierMagnetEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossSonicControlRestart.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8033E644.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8033E828.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ThrowVacuumBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/VacuumBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionTimeupAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageActionTryAgainAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerTargetBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HintCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CrashInfoCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StageTitleTask.cpp", cflags=cflags_game_cpp),
            # Player::Shadow::ShadowMotion (class name from RTTI; the filename is inferred from the
            # class). In USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P), 104 of the 110 bodies have
            # identical instruction words: 93 of them with the same relocation targets, and 11 that
            # differ only in where .sdata2 places 1.0f (the original puts it before the IK segment
            # lengths 1.6750001f and 2.525f). Of the other six,
            # fn_800B1308, fn_800B1D34, fn_800B1FB0 and fn_800B21A8 differ in stack offsets,
            # fn_800B23B0 also in size (two out-of-line operator-> calls, see the source) and
            # fn_800B36F8 in two registers swapped; all of them but fn_800B1308 also load 1.0f
            # from its moved slot. Binding fn_80049778's by-value return
            # to a const reference preserves .text size (0x5590) while shifting 5, 5, and 9 paired
            # instructions in fn_800B1FB0, fn_800B21A8, and fn_800B23B0 (stack-slot offsets and
            # argument-setup order, e.g. swapping r1+0xE0 and r1+0x110 in the first two callbacks). With the extra copies set aside as
            # entries excluded from the object comparison, the function1 operator() copy is just
            # before the static initialiser as in the original, the std::exception and
            # std::runtime_error names are in the original's order, the weak exception records at
            # the end of .data are laid out differently, and the compiled .sdata2 is writable and 0x9C
            # bytes where the original's is read-only and 0xA0 bytes. All recorded links use the
            # original object.
            Object(NonMatching, "Game/PlayerShadowMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowMotionEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerShadowTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_800B75DC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerWatch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerWeaponBase.cpp", cflags=cflags_game_cpp),
            # Normal links use the original object, so this compares the compiled object with it
            # and no link of the compiled object is observed. 55 of the 56 functions have identical
            # instruction words (compared with relocation fields masked) and relocation types; their
            # relocation targets match once symbols are paired, including six one-byte local .sbss
            # objects that are at 0x24-0x38 in the compiled section instead of 0x04-0x18. .data,
            # .bss, .sdata and .sbss match once the comparison sets aside the weak copies and
            # unreferenced objects. The compiled
            # .sdata2 holds the same five bytes but is writable and five bytes long; the original's
            # is read-only and eight bytes with its alignment. LoadTextures is one instruction
            # shorter (0xDC, original 0xE0): the original copies the file manager's address into r4,
            # moves the path into r3 and then loads the function pointer at 0x4 from r4; this build
            # loads the function pointer from r3 before it moves the path. In .rodata (0x53C bytes,
            # the original 0x540 with its tail padding), where the original also keeps the strings
            # that no code references (LoadProjects reaches its strings from the section's start
            # address), the type names of RCPtr<CScene>'s holder and of its functor base come
            # before RCPtr<CTexList>'s instead of at the end of the section.
            Object(NonMatching, "Game/TGiPause.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/folderPause.cpp", cflags=cflags_game_cpp),
            # Normal links use the original object, so this compares the compiled object with the
            # original split in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). 19 of the 20
            # functions have identical instruction words and relocations. fn_800BAF94 is 1064 bytes
            # (the original 1056; 252 words differ by position) because it forms the address of a
            # marker's record only on the branch that uses it: the original computes it before the
            # test of lbl_8057D6A0.field_0xA8.field_0x0 that leads to the hiding branch, even when
            # the entry's first word is -2 (as in the records of stages 0 to 3 and 5, 610 to 618,
            # 710 and 800 and up), and keeps the table's address in one more saved register. The
            # retained contents of .rodata, .data and .sdata2 match the original's (the original
            # has 5 and 4 more bytes of trailing padding in .rodata and .sdata2). The compiled
            # object also has 37 weak function copies, 6 weak vtables, 6 type-name strings and 7
            # RTTI records that the original does not have (exclusions from the relocatable-object
            # comparison). The original's .sdata2 is read-only where the compiled one is writable,
            # and its .sbss is 8 bytes aligned to 4 where the compiled one is aligned to 8 and
            # holds only the 1-byte guard of fn_800BB74C's static object. The order of the code
            # differs: the compiled object has the string tree's __destroy and the five functions
            # that follow it (the pair's destructor, the allocator's deallocate, __node_alloc, the
            # allocator's destroy and __alloc; 0x1A8 bytes) directly after the tree's destructor,
            # where the original has them at the end of the file's code (USA 0x800BBDF4), after
            # root, end_node, the constructor and the flag test (0xE8 bytes).
            Object(NonMatching, "Game/folderStoryRoute.cpp", cflags=cflags_game_cpp),
            # NonMatching: seven of the ten functions match. fn_800BC0C0 is 0x298 bytes (original
            # 0x2A4; 160 words differ compared by position): the original computes the window's
            # address (this + i * 28 + 4) apart from the this + i * 28 that it uses for the open and
            # close motions, where this build computes one this + i * 28 for both; its loop keeps
            # i * 4 in r27 and i * 28 in r26 (swapped here); at the two comparisons of the manager's
            # word at 0x20 with the mission's word at 0x8 it loads the manager's word into r0 and
            # the mission's into r3 (r3 and r0 here, with the cmpw operands following); and its last
            # loop copies the count's zero into the loop counter instead of loading it. The other
            # differing words follow from these: in this build the loop counter and the window
            # pointer swap r31 and r30, the last loop keeps the count and the counter in r25 and r26
            # (r26 and r27 in the original), and the window's members are reached at offsets 4
            # higher. fn_800BC364 differs in two words (the mission id is in r31 in the original and
            # r30 here). The constructor is 0xB0 bytes (original 0xA4; 31 words differ compared by
            # position): this source also sets each window's field_0x5 to false, which the original
            # leaves unset (see the constructor), and the original copies the zero of its stores and
            # its offset from the loop counter's register, where this build loads it into the
            # offset's register and copies it from there. The retained contents of .rodata, .data,
            # .sdata and .sdata2 match (the original's .rodata ends with two padding bytes and its
            # .sdata with four); the compiled .sdata2 is writable where the original's is read-only.
            # The compiled object also holds 49 weak functions, one local function, seven vtables,
            # five 0xC-byte base class lists in .data (at 0xD0, 0xEC, 0x104, 0x120 and 0x148, after
            # the 0xD0 bytes of the original's .data), eight type records with their strings, and
            # the strings of two assertions and of std::exception::what() that the original object
            # lacks; they are exclusions from the relocatable-object comparison.
            Object(NonMatching, "Game/folderTargetWindow.cpp", cflags=cflags_game_cpp),
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto), as for Game/Gadget.cpp. The original expands fn_800BCB2C, an
            # ordinary member that folderTargetWindow and other files call, into fn_800BCC54 and
            # still emits it as a function (0x800BCB2C, USA); with -inline noauto it stays a call
            # in fn_800BCC54 (0x200 bytes against 0x204), and declared inline it gets no copy of
            # its own. Revisit if the original's flags or a declaration that reproduces both are
            # found.
            Object(
                Matching,
                "Game/TGiNumberDisplay.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/CharaColliBaseCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CharaColliBody.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CharaColliBodyCharInfo.cpp", cflags=cflags_game_cpp),
            # Matching workaround: -inline auto,deferred,level=1 for this unit only (cflags_game_cpp
            # has -inline noauto), as for Game/Gadget.cpp. The original expands fn_800C961C, an
            # ordinary member that Vine.cpp and other files call, into the kept copy of the inline
            # fn_800C9484 (0x800C9484, USA) and still emits it as a function; with -inline noauto
            # fn_800C961C stays a call, fn_800C9484 is expanded at fn_800C9178's two calls and in
            # fn_800C9528's copy, and gets no copy of its own. Revisit if the original's flags or
            # a declaration that reproduces both are found.
            Object(
                Matching,
                "Game/MotionSequenceModule.cpp",
                cflags=[*cflags_game_cpp, "-inline auto,deferred,level=1"],
            ),
            Object(Matching, "Game/fn_800C9690.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x800A25E0-0x800A72E4
            # (174 functions) with its .rodata, .data, .bss, .sdata, .sbss, .sdata2 and .sbss2.
            # Paired by symbol, 166 functions have the original's instructions (relocated fields
            # aside); 164 of them also have its relocation targets, while the two boost::function1
            # swap functions call this object's local copy of std::swap for boost's any_pointer,
            # where the original calls the external one at 0x80019164. Six functions differ (raw
            # differing words, the same in all three regions): Awake's constructor (33: this, the
            # player reference and the slot pointer are kept in other registers),
            # Jet::fn_800A530C (22, one word longer: the original stores m_visible = false from
            # the hide loop's zeroed counter and copies the show loop's counter into its offset
            # register), Jet::fn_800A53D0 (47: 21 address the rotation, product and RwMatrix
            # temporaries in other stack slots, and 26 hold the loop counter, the array pointer
            # and the frame pointer in rotated registers), Jet's constructor (2: this build
            # finishes loading a string address one instruction earlier) and the two boost::function1
            # assignment operators (20 each: the original's are 0x30-byte wrappers that call
            # 0x58-byte bodies at 0x800A676C and 0x800A6A54; this build compiles each operator as
            # one 0x58-byte function with the body's code, and has no separate wrapper and body).
            # Each of the original's data objects has a counterpart with the same bytes and
            # relocations. Four of the original's split extents include trailing zero padding
            # that the compiled object's do not: CameraDemo's vtable (0x14, 0x10 compiled), the
            # guard of CreateStatic's local static (7, 1), the last .sdata2 constant and the
            # .sbss2 object (8, 4 each). The compiled object also has the RTTI records, vtables
            # and strings of std::exception, boost::bad_weak_ptr and sp_counted_base, boost's
            # placeholders _2 to _9 and the singleton's weak instance pointer, which the
            # original's object lacks, and its .sdata2 is writable where the original's is
            # read-only. As objects, the counterparts of the original's functions and the local
            # std::swap total 0x4CC8 bytes of code, 0x3C fewer than the original's 0x4D04; the
            # normal link uses the original object, so no later code moves.
            Object(NonMatching, "Game/PlayerEffect.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x800A72E4-0x800A82C8
            # (20 functions: Player::Executer, Player::WaitTalkingCommand and their template
            # copies) with its .rodata, .data, .sdata and .sdata2. Paired by symbol, 18 functions
            # have the original's instructions and relocation targets, and each of the original's
            # data objects has a counterpart with the same bytes and relocations in the object
            # comparison, which sets aside the compiled object's extra weak and local definitions
            # (the original's extent of Player::WaitTalkingCommand's vtable includes 4 bytes of
            # trailing zero padding).
            # Two differ (raw differing words, the same in all three regions): fn_800A72E4 (2: the
            # original loads the 0.0f literal before the float at 0x84 that it compares with it,
            # this build the other way round) and fn_800A78FC (144, three words longer: for command
            # 3 the original passes fn_8040BEF8's result to fn_8001E044 in place, where this build
            # copies it into a named matrix first, which also makes the frame 0x30 bytes larger).
            # The normal link uses the original object.
            Object(NonMatching, "Game/PlayerExecuter.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x800CBC1C-0x800D216C
            # (255 functions, the static initialiser at 0x800D202C among them) with its .ctors,
            # .rodata, .data, .bss, .sdata, .sbss and .sdata2. Code in that range addresses the
            # .rodata from its start (0x804B6728), which holds the FleetHolder, EggCannonBullet and
            # EGGFLEET.BIN strings. The source has bodies for 19 of the 255 functions: FleetHolder's
            # methods, its descriptor's hooks and the template copies they use. Not reconstructed:
            # Gadget::fn_800CBC1C and fn_800CBC20 at the start of the range (only data refers to
            # them, and the lowest-addressed references are this file's vtable and parameter
            # table), the EggFleet, EggCannon and EggCannonBullet code, ~EggFleet (so
            # checked_delete<EggFleet> is inlined here) and the static initialiser. The normal
            # link uses the original object. Data of the compiled object, compared with the split
            # original by contents, relocation types and relocation target symbols within the
            # original's symbol boundaries, the same in USA (GUPE8P), Japan (GUPJ8P) and PAL
            # (GUPP8P): of its 41 data objects 32 equal a whole original object. 5 equal only part
            # of a larger original symbol: four .rodata strings inside the 0x7C-byte string block
            # at 0x804B6DD4 (USA), the sp_counted_base_impl<EggFleet *, ...> type name,
            # "exception", "std::bad_alloc" and "bad_alloc", and the std::bad_alloc base-class
            # list, whose 12 bytes and std::exception type-record target occur at 0x80522F54 and
            # 0x80522FA4 inside the .data symbols at 0x80522F3C and 0x80522F94. 4 have no
            # counterpart in the split: the weak vtables of std::exception, std::bad_alloc and
            # boost::detail::sp_counted_base (the original refers to an external copy of the last
            # one) and the std::bad_alloc type record. Section sizes (original / compiled): .rodata
            # 0x820 / 0x155, .data 0x3C8 / 0x1E4, .sdata 0xA8 / 0x44, .sbss 0x68 / 0x1, .sdata2
            # 0x80 / 0x18. The compiled object has no .ctors (4 bytes in the original) or .bss (24
            # bytes): the original static initialiser (0x800D202C) stores floats into two 12-byte
            # vectors in .bss, nine words in .sbss and the .data object at 0x80522C30, none of
            # which the source defines, so no initialiser is generated. Its .sdata2 is writable
            # (WA); the original's is read-only (A).
            Object(NonMatching, "Game/FleetHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PowerDeviceCage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PowerDeviceNaked.cpp", cflags=cflags_game_cpp),
            # All 95 functions have identical instruction words and relocation types. Selecting
            # this source produces the original DOL in all three regions, but ELF validation still
            # requires native zero-filled .data labels absent from the final symbol table. In USA
            # (GUPE8P), lbl_80523550 spans 12 zero bytes: the source's weak SetAdapterState vtable
            # is selected elsewhere, leaving the same zero hole without a symbol at that address.
            # The data-symbol and discarded-copy correspondence is not fully verified, so the unit
            # retains its original-object fallback.
            Object(NonMatching, "Game/RollCircle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FireRing.cpp", cflags=cflags_game_cpp),
            # 48 of the 49 functions have identical instructions and relocations. With the
            # linker-discarded weak and local copies set aside, the whole object differs only in 2
            # words of the constructor: the order of the two argument moves of the vector assignment
            # that copies the path's start position.
            Object(NonMatching, "Game/Monster.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MonsterControl.cpp", cflags=cflags_game_cpp),
            # 58 of the 59 functions have identical instruction words and relocation types and are
            # in the original's order. The GongCSD constructor differs in 3 words, the offsets of
            # three strings from the unit's .rodata base: the original's .rodata has two blocks of
            # zero bytes, 0x1C after the TNumEdit type names and 0xC after the CharaColliBase name,
            # that this object does not have, which moves "PR0302RINGANM" and "Scene_0000" by 0x28;
            # "csdBase.h" is also 0x28 earlier: the shared reference destructor emits the original's
            # 0x20-byte deallocation error string. The original's .rodata also has strings that this
            # object lacks: "csdRCObject.h", the type names of the RCPtr holders of unsigned char
            # and CTexList, their CFunctorBase names and CResourceBase<Chao::CSD::Project>. The
            # nested CScene CFunctorBase precedes its holder name, as in the original; the CBase
            # name is also present. The holder's CBase base list is present. The functor's CBase
            # association remains inferred from the native name-pool order. This object has type
            # records, base lists and weak/local copies absent from the original unit (TNumEdit,
            # CharaColliBase, std::exception, boost::bad_weak_ptr, sp_counted_base, the boost
            # placeholders _2 to _9). It also emits weak copies of the 0x198 RCPtr<CScene>
            # destructor, the 56-byte reference-copy constructor, counted-reference Assign and
            # CMemoryAlloc::FreeObject. Weak CScene holder/CFunctorBase destructors
            # and their tables are also emitted, with CBase, holder and CFunctorBase type records.
            # Source .rodata is 867 bytes versus 1264 native bytes; .data is 412 versus 248. The
            # object comparison still matches 96 data bytes. Normal links use the original object.
            Object(NonMatching, "Game/Gong.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ShootingGameBalloon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ShootingGameManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BombingWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BombServer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GunLift.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Researcher.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnemyTarget.cpp", cflags=cflags_game_cpp),
            # 60 of the 61 functions have identical instructions and relocations, and the retained
            # data and relocations match, once the weak and local definitions (60 weak copies and
            # 18 local ones: boost and math helpers, vtables, RTTI records, string and float
            # literals and unused bind placeholders) are set aside. .sdata2 is writable (WA) here
            # and allocatable only (A) in the original, and .rodata, .data, .sbss and .sdata2 end
            # before the original's alignment padding. LamborghiniImpl::UpdatePoints (0x48C bytes
            # in both) differs in 4 positional words (USA 0x8031A688-0x8031A694) in USA (GUPE8P),
            # Japan (GUPJ8P) and PAL (GUPP8P): the original loads the first character's rotation
            # order (lwz r6,0x30(r6)) before the three stores that build the (0, 0, -1) argument of
            # fn_80410098, this source after them; aligned, 3 of the words are identical, 1 is
            # original-only and 1 source-only. Normal builds link the original object.
            Object(NonMatching, "Game/LamborghiniCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonBehaviorMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonDesireMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DiablonPartsBomb.cpp", cflags=cflags_game_cpp),
            # The part destructor has one extra pointer reload (164 versus 160 bytes).
            # Combining the two task clears in an inline member removes it, but no other
            # original site or out-of-line copy establishes that member.
            # Data agrees by contents/references; .sdata2 lacks three trailing zero
            # bytes and has a writable flag.
            Object(NonMatching, "Game/DiablonPartsCameraControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BKTank.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BKTankColi.cpp", cflags=cflags_game_cpp),
            # 27 of the 28 functions have identical instructions and relocations in all three
            # regions. BKTankController::Controller::OnCommand is 0x310 bytes here and 0x308 in the
            # original: in the AccelerateCommand case the original loads the path control pointer
            # once for the three stores of the speed and acceleration statements, this source loads
            # it before each of them (two more loads), and the saved registers of this and the
            # command are exchanged. In all three regions the original object's .sdata2 is
            # read-only (A) and the source object's writable (WA), with identical 0x18 bytes.
            # Normal links use the original object.
            Object(NonMatching, "Game/BKTankController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FrameEffectPool.cpp", cflags=cflags_game_cpp),
            # 24 of the 26 functions have identical instructions and relocations; the other two
            # are shorter than the original's, the same in every region.
            # TPjsEventActionFade::Update is 0xD0 bytes in the original and 0xCC here: after
            # testing m_kind against 3 the original loads it again for the switch, where this
            # source keeps the first load in r3. Aligned, 6 word pairs differ and 1 word is only
            # in the original. fn_80328DDC is 0x70 bytes in the original and 0x60 here: after the
            # original loads the manager pointer and tests it, it replaces a null pointer by a
            # null constant and tests the result again (cmplwi r31,0; beq; b; li r31,0 before the
            # second cmplwi); this source tests the loaded pointer once. Aligned, 1 word pair
            # differs (a branch displacement) and 4 words are only in the original. Normal builds
            # link the original object.
            Object(NonMatching, "Game/TPjsEventActionFade.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PjsEventCen.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PjsEventCt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossDesireBase.cpp", cflags=cflags_game_cpp),
            # 218 of the 219 functions have identical instructions and relocations once the weak and
            # local copies that the linker discards are removed. The static initialiser differs in 5
            # words. Two are its first two constant loads in the other order: the original loads 30
            # into f1 and then zero into f0 (USA 0x800DC37C and 0x800DC38C), this object loads zero
            # into f0 first; each value keeps its register. The other three address the three roll
            # velocities from the start of .bss here, 0x3C bytes after it in the original (see
            # below).
            # The data match by contents (the original object's absent copies set aside); .sdata2
            # also has the original order once the weak sqrtf statics of <cmath> are discarded (the
            # weak fn_8000B044 copy places 0.0001 before 1 and 70). One difference remains: the
            # original's .bss starts with 0x3C bytes that no code references, relative to which its
            # static initialiser addresses the three vectors (their type is unknown).
            Object(NonMatching, "Game/PoleHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/StoneStatue.cpp", cflags=cflags_game_cpp),
            # All 56 functions have identical instructions, and the data matches by contents once
            # the copies that the original object lacks (weak copies the linker discards and the
            # exception classes' local RTTI records) are set aside, except .sbss, where the
            # original has fn_800DDF20's guard before its pointer and this object the reverse.
            # fn_800DDF20 comes after the converting shared_ptr constructor instead of before it
            # (the original's copy looks like the out-of-line copy of an inline function).
            Object(NonMatching, "Game/Tornado.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CityChaosEmerald.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison with the split original object (local names paired by
            # position), the same in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): 82 of its 83
            # functions have identical instruction words and relocation targets.
            # - ContainerNormal::OnCommand (USA 0x800F7290) is 257 words against 258: in the
            #   VacuumCommand case the original copies the command pointer (mr r29,r31 at
            #   OnCommand+0x338, before the fn_80161880 call) and passes that copy to fn_80254384,
            #   where this build passes r31 itself. Positional: 62 of the 257 common words differ
            #   and 1 original word is unpaired; aligned: 12 pairs differ (11 branch displacements
            #   across the missing word and the register of that argument), 1 word is only in the
            #   original and none only in this build. The other calls have the original's targets.
            # Data, compared object by object with the 133 compiled copies that are absent from the
            # original split set aside (96 weak and 3 local functions, 6 weak vtables, 4 .data, 9
            # .rodata, 7 .sdata and 8 .sbss locals): every original object matches in bytes and
            # relocation targets. Without those copies the compiled .rodata, .data, .sbss and
            # .sdata2 are 0x3CF, 0x1D4, 0x4D and 0x7C bytes and end without the original's
            # section-end alignment (0x3D0, 0x1D8, 0x50 and 0x80), and the compiled .sdata2 is
            # writable and allocatable (WA, 0x3) where the original's is allocatable (A, 0x2).
            # Normal links use the original object. A USA link with the compiled object discards
            # those 133 copies. Measured in that link: the functions after OnCommand, from
            # SetTransform (0x800F7698), and the code after this file start 4 bytes earlier
            # (OnCommand's missing word); the other sections keep their addresses.
            Object(NonMatching, "Game/Container.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison with the split original object, the same in USA (GUPE8P),
            # Japan (GUPJ8P) and PAL (GUPP8P): 15 of its 17 functions have identical instruction
            # words and relocation targets. The original's ProbeGround (USA 0x800F8D2C) calls the
            # out-of-line copy of CollisionResult::fn_800F8E88 (0x800F8E88, 6 words), which
            # undecompiled code at 0x801B9E54 and 0x802A2980 also calls; this build expands that
            # inline function, so the copy is absent and ProbeGround is 88 words against 87: the
            # call becomes five instructions, and one saved register fewer renumbers r28-r31.
            # Positional: 47 of the 87 paired words differ (no relocation target differs under
            # equal words) and 1 build word is unpaired; aligned: 16 of 84 pairs differ, 3 words
            # are only in the original and 4 only in this build, and the original's call to the
            # copy has no counterpart. A link with this object fails: the two callers of the
            # copy have no definition.
            # Data, compared object by object with the 49 compiled copies that are absent from the
            # original split set aside (37 weak and 1 local function, 3 weak vtables, 1 .data, 4
            # .rodata and 3 .sdata locals): every original object matches in bytes and relocation
            # targets.
            Object(NonMatching, "Game/ContainerBehavior.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison with the split original object (local names paired by
            # position), the same in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): 136 of its 139
            # functions have identical instruction words and relocation targets when each body is
            # paired with its counterpart (the original's 0x58-byte fn_800F0404 with this build's
            # function1 copy assignment, which is equal). The differences are the absent 0x30-byte
            # function below, Initialize's call target and function1's swap. Paired by symbol name
            # only, 137 compare equal, because the 0x30-byte function and this build's copy
            # assignment share a name.
            # - The 0x30-byte function at 0x800F03D4 is absent: the original's Initialize calls it
            #   to store the grab position handler, and it calls that boost::function1's copy
            #   assignment (0x800F0404) and returns its first argument; this build's Initialize
            #   calls the copy assignment directly (symbols.txt gives the 0x30-byte function the
            #   copy assignment's name, as at 0x80054E28 and 0x800729B0 for two other function1
            #   types, so the relocation names agree). Initialize's words are identical, but its
            #   call targets the copy assignment's body instead of the 0x30-byte function.
            # - That function1's swap (0x800F045C) has identical words, but its call resolves to
            #   this object's local copy of std::swap<boost::detail::function::any_pointer> (an
            #   inline template in this build's <utility>) where the original calls the shared
            #   copy at 0x80019164.
            # Data, compared object by object with the 97 compiled copies that are absent from the
            # original split set aside (69 weak and 2 local functions, 4 weak vtables, 8 .rodata, 6
            # .sdata and 8 .sbss locals): every original object matches in bytes and relocation
            # targets. Without those copies the compiled .rodata, .data, .sdata and .sbss are 0x543,
            # 0x20C, 0xA4 and 0x3D bytes and end without the original's section-end alignment
            # (0x548, 0x210, 0xA8 and 0x40), and the compiled .sdata2 is writable and allocatable
            # (WA, 0x3) where the original's is allocatable (A, 0x2). Normal links use the original
            # object.
            Object(NonMatching, "Game/Bomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MissionClearCollision.cpp", cflags=cflags_game_cpp),
            # The data matches once the extra definitions of the compiled object are set aside for
            # the comparison (its weak copies and its local support data: TNumEdit name strings,
            # RTTI records and base lists), apart from .bss, where the original keeps 12 bytes
            # that no code reads or writes before the four line segments. The static initialiser
            # differs in 4 of its 121 words (raw): the four segments' offsets from that .bss start,
            # each 0xC more in the original. The other nine functions have identical instructions.
            # Raw section sizes as emitted, with those extra definitions (the original's in
            # brackets): .text 0xF4C (0x688), .rodata 0xD7
            # (0x70), .data 0x14C (0x150), .bss 0x60 (0x70), .sdata 0x54 (0x30), .sbss 0x30 (0x30)
            # and .sdata2 0x28 (0x28; writable here, read-only in the original), the same in USA
            # (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). Normal builds link the original object.
            Object(NonMatching, "Game/DebugMissionClearCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/RailSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DarkSpinEntrance.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SuctionPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PJSLauncher.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80305AD8.cpp", cflags=cflags_game_cpp),
            # Not matching in PAL: Load (one instruction longer, with different registers) and
            # DrawMenu (two rectangles' stack slots swapped); the USA and Japan object, only the
            # getter, matches.
            Object(NonMatching, "Game/fn_80305BE8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcSound.cpp", cflags=cflags_game_cpp),
            # Not matching: phaseImpl::UnkSlot1 (two registers swapped in the language check,
            # four words, in all three regions).
            Object(NonMatching, "Game/AdvRealMemoryCheck.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SecretDisk.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BlackBull0210CtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GiantLantern.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GravityChangeSwitch.cpp", cflags=cflags_game_cpp),
            # 35 of 36 functions have identical words and relocations, and the data matches once
            # the linker-discarded weak and local copies are set aside. The constructor is 185
            # words in the original and 184 here: in the branch for a stored state of 3, the
            # original loads the com id into r30 before the fn_800CB69C call and zero-extends it
            # with clrlwi for fn_801690D0, where this build loads it into r4 after the call (a
            # local copy of m_comId moves the load but leaves mr for the clrlwi).
            Object(NonMatching, "Game/ElecAccessPanel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0510ModeCtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0510.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0410.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0410ModeCtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DevilDoom.cpp", cflags=cflags_game_cpp),
            # 77 of the 78 functions match, in all three regions. BELOW_HALF's constructor (0x2A8
            # bytes, the original's size) differs in 38 of its 170 words, register numbers only: the
            # original keeps the unit in r30 and passCharPose in r31 (mr r30, r3 at 0x8030D208, USA
            # (GUPE8P)), this build the other way round. The normal build therefore links the
            # original object. A separate link with this build's object in its place gives a
            # main.dol of the original's size that differs from the original in those 38 words only,
            # in each region; its map keeps 0x234 bytes of .rodata, 0x380 of .data, 0x90 of .sdata
            # and 0x48 of .sdata2 from this object at the original's addresses (the original's
            # .rodata extent is 0x238 with its trailing alignment). The compiled .sdata2 is 0x58
            # bytes with flags WA before the link drops the copy of sqrtf's two constants; the
            # original's is 0x48 with flags A.
            Object(NonMatching, "Game/DevilDoomModeCtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/VacuumContainer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BaseDoor.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison with the split original object (local names paired by
            # position), the same in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): 81 of its 82
            # functions have identical instruction words and relocation targets.
            # - ContainerHard::OnCommand (USA 0x800FA378) is 232 words against 233, the residual of
            #   ContainerNormal::OnCommand in Game/Container.cpp: in the VacuumCommand case the
            #   original copies the command pointer (mr r29,r31 at OnCommand+0x2D4, before the
            #   fn_80161880 call) and passes that copy to fn_80254384, where this build passes r31
            #   itself. Positional: 62 of the 232 common words differ and 1 original word is
            #   unpaired; aligned: 12 pairs differ (11 branch displacements across the missing word
            #   and the register of that argument), 1 word is only in the original and none only in
            #   this build. The other calls have the original's targets.
            # Data, compared object by object; the relocatable-object comparison excludes 135
            # compiled copies that the original object does not have (98 weak and 3 local functions,
            # 6 weak vtables, 4 .data, 9 .rodata, 7 .sdata and 8 .sbss locals): every retained
            # original object matches in bytes, and the relocations name the original's symbols with
            # the original's addends (once the copies are excluded, the functions after OnCommand
            # start 4 bytes lower). Without those copies the compiled .rodata, .data, .sbss and
            # .sdata2 are 0x3C1, 0x1D4, 0x49 and 0x74 bytes and end without the original's
            # section-end alignment (0x3C8, 0x1D8, 0x50 and 0x78), and the compiled .sdata2 is
            # writable and allocatable (WA, 0x3) where the original's is allocatable (A, 0x2).
            # Normal links use the original object. A USA link with the compiled object keeps the
            # original's section addresses, and their sizes except that .text is 4 bytes smaller; in
            # it the functions from SetTransform (0x800FA71C) on, and the code after this file,
            # start 4 bytes earlier.
            Object(NonMatching, "Game/ContainerHard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ContainerUnbreak.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ContainerWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DashPanel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DashRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EnergyCore.cpp", cflags=cflags_game_cpp),
            # 45 of 46 functions have identical words and relocation targets, and the data
            # matches once the linker-discarded weak and local copies are set aside. UpdateBody
            # (0x801036E4) is 141 words instead of 142: the original's dispatch on m_step compares
            # with 1 and 0 and is followed by a branch that nothing reaches (b at 0x80103760,
            # UpdateBody+0x7C). The branch is unexplained: a further case label is one possible
            # cause, but nothing stores a value other than 0 or 1, so the source has the two cases
            # and no such label. Compared position by position, 114 of the 141 words differ and
            # the original's last word has no counterpart; with the missing branch set aside,
            # only the four dispatch branches before it differ (beq, bge, bge and b at 0x8010374C,
            # 0x80103750, 0x80103758 and 0x8010375C, each 4 bytes shorter). The four
            # section-relative relocations to functions after UpdateBody (in CreateStage, Create,
            # CreateProbe and the vtable) have the same targets with addends 4 lower, and the
            # function-local static of the parameter label callback and its guard are numbered
            # s_form$614 and init$615 here (s_form$612 and init$613 in symbols.txt).
            Object(NonMatching, "Game/Fan.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Fire.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Fruit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GoalRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HealingUnit.cpp", cflags=cflags_game_cpp),
            # Compared with the split original object (USA, Japan and PAL alike), with the symbols
            # the link discards set aside (weak copies and locals), 58 of the 60 functions have
            # identical words and relocations (targets resolved to their symbols). UpdateBody
            # (0x8010A1DC, USA) is 109 words against 108: the original's state dispatch compares
            # with 2 first and has one unreachable branch, as a switch with a fourth, empty case 3
            # compiles, where this build compares with 1 first; nothing in the file stores 3, so the
            # source keeps the three cases. Raw words in USA: by position, 79 of the first 108
            # differ and this build has 1 more; with the instructions aligned by mnemonic, 6 paired
            # words differ, 1 is original-only and 2 are source-only. The constructor differs in 3
            # of its 181 words, all immediates that are offsets into .rodata (below). The 60
            # functions are in the original's relative order. Data, by contents with the discarded
            # copies set aside: .data, .sdata and .sdata2 match; the original's .rodata has 0x1C
            # zero bytes after the three axes (the strings after them sit 0x1C lower here) and ends
            # with the string "string constructor: n > max_size\n", which this object lacks. In
            # .sbss the original has both accessor guard bytes after the last boost tag object and
            # then both pointers, where this build puts each guard after its pointer; in .bss it has
            # both destructor-chain records before the registry and the manager, where this build
            # interleaves them. Section flags: the original's .sdata2 is read-only (A), this
            # object's is writable (WA), in all three regions. Linked in place of the original
            # (USA), this object keeps 0x320 bytes of .rodata against the original's 0x360 and 0x30
            # bytes of .sbss (up to the next 8-byte-aligned object) against 0x28, the extra
            # alignment coming from the interleaved guards and pointers; .data, .bss, .sdata and
            # .sdata2 keep the original sizes.
            Object(NonMatching, "Game/HintRing.cpp", cflags=cflags_game_cpp),
            # 122 of 124 functions are identical in every word and relocation. The data sections
            # and their relocations match once the linker-discarded weak and local copies are set
            # aside; .sdata2 is allocatable (A, flags 0x2) in the original and writable and
            # allocatable (WA, 0x3) here, and its 0x6B bytes are padded to 0x70 in the original.
            # Two functions differ in instruction order (counts: positional = word i against word
            # i, raw word or relocation target; aligned = instructions matched up as sequences):
            # - ItemBox::OnCommand (0x8010C110), 64 words each: the original copies the command
            #   pointer to r3 before it compares m_type with 10 (0x8010C1D8), the compiled code
            #   after that test. Positional: 5 raw words differ, no further relocation-target
            #   difference. Aligned: 1 original-only and 1 source-only word (the moved copy); the
            #   bne after the test keeps its word and in both versions skips the optional icon load
            #   to the same lwz r5 (0x8010C1E8), which sits one word earlier here, so it pairs as
            #   differing when branch-target offsets are compared and as equal when raw words are.
            # - fn_8010DE60 (0x8010DE60), 92 words each: the original stores the zero vector for
            #   the HomingJumpCommand (0x8010DF70-0x8010DF80) before the allocation, the compiled
            #   code after the allocation and its null test. Positional: 10 raw words differ, no
            #   further relocation-target difference. Aligned: 0 paired-differing, 6 original-only,
            #   6 source-only words.
            Object(NonMatching, "Game/ItemBox.cpp", cflags=cflags_game_cpp),
            # 63 of the 66 functions of the original split object have identical words and
            # relocations (USA, Japan and PAL alike). Counts: positional = word i against word i;
            # aligned = instructions matched up, as paired-differing, original-only and
            # source-only words.
            # - UpdateBody (0x80113C3C), 109 words against 110: the original's dispatch on m_state
            #   compares with 2 (beq, then bge past the switch), then with 0, and ends with a branch
            #   nothing reaches, the compare tree MWCC builds for the case values 0, 1, 2 and 3.
            #   Nothing in the file stores 3 in m_state, so the source has only the three cases.
            #   Positional: 99 of the first 109 words differ and this build has 1 more; aligned: 7
            #   paired-differing, 0 original-only, 1 source-only.
            # - CollectTouchedRings (0x80112AF4), 96 words against 92: the original passes
            #   IsTouched a bool built with branches (li 0, then li 1 when Test(2) returns true) and
            #   kept in r28, so it saves r28-r31, where this build passes the result in place and
            #   saves r29-r31. Positional: 59 of the first 92 words differ and the original has 4
            #   more; aligned: 8 paired-differing, 4 original-only, 0 source-only.
            # - OnCommand (0x801124E8), 226 words against 227: for command 0x14 this build computes
            #   the address of the command's m_target once before the loop and keeps it in a saved
            #   register, so it saves r26-r31 and counts in r26, where the original adds 0x14 inside
            #   the loop (0x80112548), saves r27-r31 and counts in r27. Positional: 217 of the first
            #   226 words differ and this build has 1 more; aligned: 11 paired-differing, 1
            #   original-only, 2 source-only.
            # Data: once the linker-discarded weak and local copies are set aside, .rodata, .data,
            # .sdata, .sbss and .sdata2 match the original by contents, up to section-end
            # alignment; the original's .sdata2 is allocatable (A, 0x2) and this object's writable
            # and allocatable (WA, 0x3).
            Object(NonMatching, "Game/Ring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Rocket.cpp", cflags=cflags_game_cpp),
            # 100 of the 104 functions are identical in every word and relocation target (local
            # names resolved). The four others, compared word by word (USA, GUPE8P):
            # - OnCancel (0x80117614) is 23 words against 21: the build saves and restores r31 and
            #   loads the 1 it stores at 0x30 of fn_800BADE8's object into r31 before that call,
            #   where the original loads it into r0 after the call. Position by position 17 of the
            #   21 words differ and 2 build words are unpaired; aligned, 2 words differ (li, stw)
            #   and 2 are build-only (stw/lwz r31).
            # - The function1<void, SavePointSelect::Args &> copy assignment is a 12-word function
            #   in the original (fn_8011806C, 0x8011806C) that calls the 22-word body
            #   (0x8011809C); boost/function.hpp has the body only, so UpdateBody's two
            #   assignments (UpdateBody+0x1CC, +0x258) call the body directly (2 relocation
            #   targets differ) and the 12-word function has no counterpart.
            # - That function1's swap (0x801180F4) calls a 32-byte local copy of
            #   std::swap<any_pointer> in this object, where the original calls the kept copy at
            #   0x80019164 (1 relocation target; the local copy is build-only, and a source-enabled
            #   link keeps it, at 0x8011812C in USA).
            # The ten tree helpers of the two std::map members of Unk801A2AF4 (__destroy,
            # deallocate, __node_alloc, destroy, __alloc) follow the trees' destructors here and
            # come last, before the static initialiser, in the original; a non-inline __destroy in
            # the shared map header gives the original order but changes five other objects.
            # Compared by contents, with the 87 copies that a source-enabled link discards set
            # aside (57 weak and 3 local functions; 3 weak vtables in .data, which the original
            # keeps as zero-filled holes; 8 .rodata, 7 .sdata and 9 .sbss locals), every original
            # data object matches in bytes, relocations and place; the retained local std::swap
            # copy above is not one of them. The compiled .bss and .sdata2 are 0x7C and 0x1C
            # bytes, 4 bytes shorter than the split's 0x80 and 0x20; in the source-enabled link
            # the next object starts 4 bytes after each of them (alignment padding), so there they
            # take 0x80 and 0x20 bytes, as in the split. .sdata2 is writable in the compiled
            # object where the split's is read-only.
            Object(NonMatching, "Game/SavePoint.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetCharacter.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison, the same in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): 47
            # of the 49 functions of the original split have the original's words and relocation
            # targets. Create (124 words) loads record.num (lwz r0,0xC(r24)) and compares it before
            # the three stores of the speed vector where the original stores first: 8 words differ
            # positionally; aligned, 2 words are only in the original and 2 only here. OnCommand (32
            # words) copies the rotation component by component, storing each one right after its
            # load, where the original loads all three (0x68, 0x64, 0x60) before the first store: 8
            # words differ positionally; aligned, 3 paired words differ, 2 are only in the original
            # and 2 only here, with the same stack slot and the same call to fn_80238A78. Data, by
            # contents with the 88 compiled symbols absent from the original split set aside (27
            # local, 61 weak), matches in .rodata, .data (the original has zero-filled words where
            # the compiled object holds five weak vtables), .sdata, .sbss and .sdata2. The compiled
            # .rodata, .sdata and .sbss (0x354, 0x84 and 0x3D bytes; 0x22F, 0x44 and 0x1D without
            # the set-aside symbols) end without the original's section-end alignment (0x230, 0x48
            # and 0x20), and the compiled .sdata2 is writable and allocatable (WA, 0x3) where the
            # original's is allocatable (A, 0x2).
            Object(NonMatching, "Game/ScatteringRing.cpp", cflags=cflags_game_cpp),
            # 12 of the 13 functions are identical in every word and relocation. The data contents
            # and relocations match once the 44 linker-discarded copies (9 local, 35 weak) are set
            # aside, with these differences in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): the
            # original's .sdata2 is allocatable (A, flags 0x2) and the compiled one writable and
            # allocatable (WA, 0x3), and the compiled sections end without the original's alignment
            # padding (.rodata 0x3F bytes against 0x40, .data 0x64 against 0x68, .sbss 0x4 against
            # 0x8). Because RemoveLocks is 16 bytes shorter, the functions after it (UpdateBody, the
            # destructor, the constructor, RemoveLockPart, a weak_ptr constructor and the static
            # initialiser) start 0x10 lower in .text. RemoveLocks (USA 0x8011B754) is 14 words
            # against the original's 18: the original stores zero into both members of its
            # part-walk context (0x8011B76C and 0x8011B770) and then stores the arguments over
            # them, where this build stores only the arguments, in another order. Positional (word
            # i against word i): 12 of the 14 common words differ and the original's last 4 have
            # no counterpart; aligned (instructions matched up): no pair differs, 6 words are only
            # in the original and 2 only in this build.
            Object(NonMatching, "Game/SecretDoor.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison (compiler literals paired by contents), the same in USA
            # (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P): 33 of the 34 functions of the original
            # split have the original's instructions and relocation targets. UpdateBody (USA
            # 0x8011C1E0) searches the key list with a flag that is cleared before the loop and set
            # at a match; the original sets 1 at the match and 0 when the loop ends, then tests that
            # value. Both are 61 words with the same relocation targets. Positional (word i against
            # word i): 12 words differ (0x8011C234-0x8011C264); aligned (instructions matched up): 7
            # pairs differ, 3 words are only in the original and 3 only in this build. The data
            # contents match once the 68 linker-discarded copies (50 weak, 18 local) are set aside,
            # with these differences: the original's .sdata2 is allocatable (A, flags 0x2) and the
            # compiled one writable and allocatable (WA, 0x3); the compiled .rodata, .bss, .sdata
            # and .sbss end without the original's alignment padding (0xF2 against 0xF8, 0x14
            # against 0x18, 0x24 against 0x28, 0xD against 0x10); and the RTTI name strings are
            # pooled in another order: the original pools "Task", "Gadget" and
            # "SecretKey::SecretKey" after the constructor's "col" and "mtn" and after the
            # allocator's "Memory allocation failure", where this build pools them first. Linked in
            # place of the original object (USA), with every function the same size, 38 words
            # differ: 16 in .text (the 12 UpdateBody words, 0x8011C588 in the allocator, 0x8011C76C,
            # 0x8011C814 and 0x8011C828 in the constructor), 13 in .rodata (0x804BD370-0x804BD3A0),
            # 3 in .sdata (the name words of the Task, Gadget and SecretKey RTTI records) and 6 in
            # .sdata2 (0x805F3D38-0x805F3D4C). A USA test build with a second class, whose virtual
            # destructor is defined after SecretKey's members, gives the original's string order,
            # leaving only the 12 UpdateBody words different. The PAL RC1 prototype has the RTTI
            # name "SecretKey::VacuumSecretKey" (0x804BA15C), whose record a table references; the
            # retail executables lack that name. That a class removed from retail explains the
            # pool order is inferred.
            Object(NonMatching, "Game/SecretKey.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetParticle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetVehicle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Spring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Switch.cpp", cflags=cflags_game_cpp),
            # All 31 functions have identical instructions, and the other sections match by
            # contents with the discarded weak and local copies set aside (52 weak, 18 local).
            # .sdata2 holds the same literals in another order: the original has 180.0f
            # (UpdateBody's angle limit) at +0x64, before 360.0f, 4 bytes of padding and the
            # int-to-float constant (0x80 bytes); this object creates 180.0f after them (+0x70,
            # no padding, 0x7C bytes), so the loads of those three constants and of "col" and
            # "mtn" (CopyFromOwner, UpdateBody, constructor) have other offsets. The original order
            # fits an out-of-line copy of an inline degrees-to-radians function (the body at
            # 0x8000AB90) emitted after UpdatePosition and discarded by the linker, where this
            # source calls fn_8000AB90 as an external function (inferred).
            Object(NonMatching, "Game/TargetSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/UpDownReel.cpp", cflags=cflags_game_cpp),
            # 34 of the 35 functions have identical instructions and relocations. By contents,
            # with the 96 weak and local copies this object has and the original does not set
            # aside (76 weak, 20 local), the data, symbols and relocations match, except four
            # relocations that point 8 or 4 bytes lower: the jump table's entries for states 5 and
            # 6 point into the tail of UpdateBody, and the vtable's destructor entry and the
            # .ctors entry point after it. UpdateBody (USA (GUPE8P) 0x80122580) is 259 words
            # against the original's 261: in each of its two weapon put-down blocks the original
            # loads the "weapon" parameter into r30 before the position's copy construction
            # (0x800091EC) and moves it to r3 for fn_8011E938, where this build loads it into r3
            # just before that call, so each block is one word longer in the original. In the
            # relocatable objects 54 of the 259 common words differ positionally: 8 earlier
            # branches to the code after the switch, and 46 of the 48 words from the branch before
            # the first block to the end, which this build has one word earlier after the first
            # block and two after the second; 15 of the 54 original words are branches.
            Object(NonMatching, "Game/Stick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TurnOver.cpp", cflags=cflags_game_cpp),
            # 51 of 54 functions are identical in every word and relocation in USA, Japan and PAL.
            # The data contents and relocations match once the 98 linker-discarded copies (33 local,
            # 65 weak) are set aside, with two differences in every region: the original's .sdata2
            # is allocatable (A, flags 0x2) and the compiled one writable and allocatable (WA, 0x3),
            # and the compiled sections end without the original's alignment padding (.sdata2 0x1B
            # bytes against 0x20). Three functions keep their length but differ in register use or
            # order (positional: word i against word i; aligned: instructions matched up):
            # - SetWarpHole::UpdateBody (0x8012A1F8, 40 words): the original loads m_comId into a
            #   second saved register before it calls GetInstance (0x8012A24C) and saves r30-r31
            #   with stmw/lmw; compiled, the load comes after the call and the function saves only
            #   r31, so the this register differs in every member access: 13 words differ by
            #   position; aligned, 9 pairs differ and 2 words are only in each.
            # - The ManagerTask destructor (0x80129B50, 52 words; 51 in Japan and PAL): the original
            #   loads the 1 for field_0x30 of the fn_800BADE8 object after that call (0x80129BD8);
            #   compiled, it is loaded into a saved register before the call: 5 words differ by
            #   position; aligned, 1 pair differs and 2 words are only in each.
            # - ManagerTask::Update (0x80129640, 214 words): the same store at its start, made when
            #   fn_802E5810 is false (0x80129668): 3 words differ by position; aligned, 1 pair
            #   differs and 1 word is only in each.
            Object(NonMatching, "Game/WarpHole.cpp", cflags=cflags_game_cpp),
            # fn_8040C55C's instructions match. fn_8040C3EC (92 words) differs in 13 positional raw
            # words, all from instruction order: the original loads the dot product's first terms
            # before it copies from, to and the result slot into saved registers. Its threshold load
            # at +0x90 has the same instruction and value but refers to .sdata2+0 in the original
            # and .sdata2+0x18 here. The functions load 1.0f and 0.0f (fn_8040C55C also 0.5f) from
            # the original's shared .sdata2 pool, which this unit does not own (4 and 7 load
            # words), and fn_8040C55C's index table is 12 bytes against the original's 16-byte
            # .rodata extent (its last word is zero; likely alignment padding).
            Object(
                NonMatching,
                "Game/fn_8040C3EC.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/ShootingGameScore.cpp", cflags=cflags_game_cpp),
            # With the weak and local copies the linker discards set aside, all 56 functions have
            # identical relocations and 54 have identical instructions. The original's .bss is 0xF8
            # bytes with the three static size vectors at 0xC, 0x18 and 0x24. ApplyScale and the
            # static initialiser form the pooled base address 0x8057FFA8 (USA), the first byte of
            # the 0xC bytes before the vectors, but no instruction in the file reads or writes those
            # 0xC bytes or the 0xC8 bytes after the vectors, and what occupies them is unknown, so
            # the .bss here is 0x24 bytes with the vectors at 0x0, 0xC and 0x18. ApplyScale and the static initialiser address the vectors from the pooled
            # .bss base, so ApplyScale differs in three words (USA 0x8012AF58, 0x8012AFD8,
            # 0x8012B030) and the static initialiser in six (0x8012C8C4, 0x8012C8CC, 0x8012C8D0,
            # 0x8012C8D8, 0x8012C8E4, 0x8012C8F0), each a displacement 0xC lower. Compared by
            # contents with the discarded copies set aside (the dropped weak vtables as zero-filled
            # holes), .sdata2, .sbss and .ctors match. The original also has the RTTI base lists of
            # Player::PlayerCommand and of an unnamed class derived from it (0x20 bytes at
            # .data+0x26C) and a zero-filled hole 0x18 bytes longer after them, the CharCommand and
            # Player::PlayerCommand RTTI records (.sdata+0x4C, 0x10 bytes) and their names
            # (.rodata+0x24C, 0x24 bytes). No instruction in the file refers to these records, and
            # the declarations that emitted them are not identified, so the boost::bad_weak_ptr base
            # list, the std::exception RTTI record and its name sit lower here (.data 0x2B0, .sdata
            # 0x54 and .rodata 0x25B bytes against 0x2E8, 0x68 and 0x280).
            Object(NonMatching, "Game/Weight.cpp", cflags=cflags_game_cpp),
            # Relocatable comparison (local names resolved), the same in USA (GUPE8P), Japan
            # (GUPJ8P) and PAL (GUPP8P): all 71 functions of the original split have identical
            # instruction words, and all but function1<void, GadgetColliDetectArgs &>::swap have the
            # original's relocation targets.
            # - The swap calls a 32-byte local copy of std::swap<any_pointer> in this object, where
            #   the original calls the kept copy at 0x80019164 (1 relocation target; the local copy
            #   is build-only, and a source-enabled link keeps it).
            # - The function order differs in one place (see the note in the source): fn_800F5980
            #   and the four function1<void, GadgetColliDetectArgs &> members it calls (0x188 bytes)
            #   follow the constructor's other out-of-line functions instead of coming after the
            #   sp_counted_base_impl constructor.
            # Data, compared by contents with the 102 copies that a source-enabled link discards set
            # aside (69 weak and 2 local functions; 5 weak vtables in .data, which the original
            # keeps as zero-filled holes; 10 .rodata, 8 .sdata and 8 .sbss locals): every original
            # object matches in bytes, relocations and place except the last two .rodata strings,
            # the RTTI names of the segment's sp_counted_base_impl and checked_deleter. The original
            # names the segment class Sonicteam::System::Geometry::Line (0x84 and 0x3A bytes), where
            # UnkSegment_80020A20 gives 0x68 and 0x2C, so .rodata is 0x2C bytes shorter and the
            # checked_deleter type record's name pointer moves with it. The sp_counted_base_impl
            # vtable names the original's functions, which sit at other .text offsets because of the
            # moves above. The compiled .data, .sdata, .sbss and .sdata2 end without the original's
            # alignment padding (0x1C4 against 0x1C8, 0x74 against 0x78, 0x21 against 0x28, 0x34
            # against 0x38), and .sdata2 is writable in the compiled object where the split's is
            # read-only. As raw relocatable sections, with the discarded copies included, the
            # compiled .text, .rodata, .data, .sdata, .sbss and .sdata2 are 0x2BE8, 0x3C4, 0x1C4,
            # 0xB4, 0x41 and 0x34 bytes against the original object's 0x19CC, 0x2C8, 0x1C8, 0x78,
            # 0x28 and 0x38. A normal build links the original object.
            Object(NonMatching, "Game/CatchStick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8005A300.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80054DD0.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80096B64.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TGiHPGaugeBoss.cpp", cflags=cflags_game_cpp),
            # 23 of the 24 functions have identical instruction words and relocations. Update
            # differs in 5 of its 96 words: the pointer to the manager's state is in r29 and the
            # loop counter in r28, the other way round from the original. Normal links use the
            # original object.
            Object(NonMatching, "Game/TGiHdGage.cpp", cflags=cflags_game_cpp),
            # 24 of the 25 functions have identical instruction words and relocations. Update
            # differs in 6 of its 73 words: the manager's entry is in r31 and the loop counter in
            # r30, the other way round from the original. Normal links use the original object.
            Object(NonMatching, "Game/TGiHissatu.cpp", cflags=cflags_game_cpp),
            # Normal links use the original object, so this compares the compiled object with the
            # original split. All 50 functions have identical instruction words (compared with
            # relocation fields masked) and relocations of the same types in USA (GUPE8P), Japan
            # (GUPJ8P) and PAL (GUPP8P); the targets match by symbol name or, for unnamed local
            # objects, by content and order (the compiled .data, .sdata and .sbss objects that they
            # reach are at other offsets, after the weak copies' objects). .data, .sdata, .sbss and
            # the contents of .sdata2 (0x3C bytes against the original's 0x40 with tail padding)
            # match once the comparison sets aside the weak copies, the type records that only they
            # reference and the unreferenced placeholders _2 to _9. In .rodata (0x52F bytes against
            # the original's 0x530 with its tail padding) the type names of RCPtr<CScene>'s holder
            # and of its functor base (0x94 bytes) come after CResourceBase<Project>'s, at 0x3D8,
            # instead of at 0x26C, so the 0x16C bytes between come 0x94 bytes earlier and the type
            # records of sp_counted_base and of the gauge's sp_counted_base_impl point 0x94 bytes
            # lower. With __tree::__destroy defined without inline in <map> the names come in the
            # original's order, but the __destroy copies of six NonMatching units (csdTexList,
            # csdmNode, csdmScene, ElecBar, SavePoint, fn_801A4430) then expand allocator calls
            # that their originals make out of line (measured in USA).
            Object(NonMatching, "Game/GiHPGaugeEnemy.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TGameInfomation.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_800532F8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80422070.cpp", cflags=cflags_effect),
            Object(Matching, "Game/fn_804220CC.cpp", cflags=cflags_effect),
            # These slices cover USA (GUPE8P) 0x80425170-0x8042631C.
            # Original Remove and Create calls reach the tail's operator== and shared/weak pointer
            # constructors, which the current compiler emits locally in EffectManager.cpp. This
            # suggests a common original file; the original pre-link bindings and filename are
            # unknown. Keep the eight-byte Matching factory separate until the whole object matches.
            Object(Matching, "Game/fn_80425858.cpp", cflags=cflags_effect),
            # The six method bodies have identical instruction words and named call targets.
            # Their local template copies correspond to bodies in the original tail range, so
            # retaining the original tail does not replace these local definitions. The fifteen tail
            # exception records occur across both source objects; only the shared_count action
            # padding differs (original 0x0255). Original RTTI, vtables and the one-byte deleter
            # tag at USA 0x805E1500 remain in separate automatic data units.
            Object(NonMatching, "Game/EffectManager.cpp", cflags=cflags_effect),
            # Of the nine named bodies, eight have identical instruction words. The 748-byte
            # loader differs in four words that set up strncmp's arguments. The unit's EFFD string,
            # float literals and jump-table targets agree by contents. The other nine original
            # bodies are Boost helpers emitted by EffectManager.cpp; their instruction words
            # agree, but the separate objects do not reproduce the original code/data ownership.
            # The compiled object orders fn_80425C34 through fn_80425E68 before the loader;
            # the EffectManager destructor and constructor come last, after the EffectElement
            # constructor.
            Object(NonMatching, "Game/fn_80425860.cpp", cflags=cflags_effect),
            Object(Matching, "Game/fn_8042A2D8.cpp", cflags=cflags_effect),
            Object(Matching, "Game/EffectGlobalParam.cpp", cflags=cflags_effect),
            Object(Matching, "Game/EffectLensFlare.cpp", cflags=cflags_effect),
            Object(Matching, "Game/EffectShimmer.cpp", cflags=cflags_effect),
            # Update retains six register-word differences; the other seven bodies have
            # identical instruction words.
            Object(NonMatching, "Game/EffectLocus.cpp", cflags=cflags_effect),
            # Matching workaround: Render uses six independent literal-address pairs;
            # pooling introduces a shared base. Revisit when this file's original
            # compiler settings are recovered.
            # Render retains 132 paired word differences with equal 2148-byte bodies;
            # its frame, register allocation and vertex scheduling still differ.
            # Update retains five paired differences and ten native tail words
            # (source 32 bytes, native 72), without the original terminal tests,
            # which perform no further operation.
            Object(NonMatching, "Game/EffectRayRW3.cpp", cflags=cflags_effect),
            # Matching workaround: separate literal addresses include lis/addi pairs; pooling
            # shares a base. It changes the exact filter from 1380 to 1272 bytes, capture from
            # 1732 to 1636, constructor from 800 to 784, and compositor from 4232 to 4044 bytes.
            # Revisit when this file's original compiler settings are established.
            # The compositor lacks three address-add instructions and retains register/scheduling
            # differences (4232 source bytes versus 4244 original bytes); the other 14 bodies match.
            Object(NonMatching, "Game/fn_8042E208.cpp", cflags=cflags_effect),
            # Matching workaround: the constructor and compositor address literals independently;
            # pooling introduces a shared rodata base. Revisit when the original flags are known.
            Object(Matching, "Game/fn_8042D204.cpp", cflags=cflags_effect),
            # The vertex builder retains address-materialization, stack and instruction-layout
            # differences (2564 source bytes versus 2568 original bytes). Its exception
            # record and the parameter constructor's exception-record order also differ.
            Object(NonMatching, "Game/fn_80430A54.cpp", cflags=cflags_effect_rw3),
            # All ten relocatable bodies match, but the weak delete helper precedes the
            # destructor and constructor instead of following them. Text placement and
            # exception-index order differ; the kept text extent remains 1748 bytes.
            Object(NonMatching, "Game/EffectManagerRW3.cpp", cflags=cflags_effect_rw3),
            Object(Matching, "Game/EffectObjectRW3.cpp", cflags=cflags_effect_rw3),
            # Matching workaround: the EffectParticle3DRW3 constructor addresses each float
            # literal independently. Pooling adds a shared base and shortens it by 64 bytes.
            # Revisit when this original file's compiler settings are recovered.
            Object(NonMatching, "Game/fn_80432D58.cpp", cflags=cflags_effect),
            Object(Matching, "Game/fn_804340CC.cpp", cflags=cflags_effect_rw3),
            # Render retains 656 paired instruction-word differences and one source tail
            # word (source 3660 bytes, native 3656). The Data48 vertex builder retains 419
            # paired differences and two native tail words (source 1956 bytes, native 1964).
            # Both retain instruction-layout and register differences. The Shimmer ctor differs
            # by one instruction; fn_80436128 retains seventeen register-word differences.
            Object(NonMatching, "Game/fn_804342CC.cpp", cflags=cflags_effect_rw3),
            # Matching workaround: these two units address literals independently in the
            # original. Keep unpooled addressing until their original build options are known.
            # fn_804372A8 retains six register-word differences; fn_80437118 (400 bytes)
            # and the manager wrapper (44 bytes) have identical instruction words.
            # fn_804376EC is 1312 versus 1320 bytes, with 205 common-position word
            # differences and two unpaired original words. Scheduling and address selection
            # differ: the original uses two additional addi instructions for the 0.5f and
            # unsigned-conversion-bias addresses, which this build folds into loads.
            # The cause of the address-selection difference remains unresolved.
            Object(NonMatching, "Game/fn_80437118.cpp", cflags=cflags_effect),
            # Nine function bodies match. fn_80437C40 is 2584 bytes on both sides,
            # with 57 differing instruction words within +0x19C..+0x304 from literal
            # addressing, scheduling and register allocation. Eight literal relocation
            # sites move; their targets are unchanged.
            Object(NonMatching, "Game/fn_80437C40.cpp", cflags=cflags_effect),
            Object(Matching, "Game/EffectGlobalParamRW3.cpp", cflags=cflags_effect_rw3),
            # Four functions match; the vertex builder is 2604 versus 2736 bytes, with
            # vertex-copy, stack and instruction-layout differences (the original also copies the
            # point's position into a local component by component, where this build calls the
            # vector's copy constructor).
            Object(NonMatching, "Game/EffectLocusRW3.cpp", cflags=cflags_effect_rw3),
            Object(Matching, "Game/CameraModeMtnViewer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponStickBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/FallBuildingHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ChaoHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Cream.cpp", cflags=cflags_game_cpp),
            # Relocatable-object comparison: all functions but UpdateBody match, words and
            # relocations. UpdateBody is 65 words against 66: after the compare tree of the switch
            # on the state the original has an unreachable branch to the end of the switch (the
            # code of a case label with no statements, which this source does not have). By
            # position 54 of the 66 words differ (every word after it shifts by one). Pairing the
            # compare tree's branches by control flow, the four reachable branches (beq, two bge
            # and b) differ only in their displacements and the unreachable b (USA 0x801F7A90) is
            # original-only; every other word matches. Relocation targets are unchanged. Normal
            # builds link the original object.
            Object(NonMatching, "Game/ElecCircuit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecCircuitEntrance.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecCristalWallSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EffectGlobalParamUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/MessageTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/PlayerBehaviorFirstMeet.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcMotion.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/EggMonitorMotion.cpp", cflags=cflags_game_cpp),
            # Game/TGiCommandWindow.cpp: of the original's 42 function bodies, 41 have byte-identical
            # counterparts. TGiCommandWindowImpl::UpdateWindow (USA 0x801FE09C, 0x674 bytes)
            # compiles 8 bytes longer: the original reuses the vehicle icons of the first comparison
            # of its vehicle test past the `||`, where the source loads both again, and r26 and r27
            # swap; 223 of its 413 paired words differ in place (the source comment has the
            # details). The candidate also carries 149 template and library bodies the original
            # object lacks (147 weak; two local: the CSD RCPtr<unsigned char>::Assign helper
            # instance and std::swap<boost::detail::function::any_pointer>) with their vtables and
            # type records in .data and .sdata. Its .sbss is 0x31 bytes against the split's 0x18:
            # bind's unused placeholders _2-_9 have no original counterpart, and the last guard
            # byte is 1 byte where the original's label is 8. .rodata equals the original's first
            # 0x5FD bytes (the original pads to 0x600); .sdata2 has the original's bytes, but the
            # candidate's section is writable (flags WA against the original's A). The 41 paired
            # bodies and 16 paired data objects have the original's relocation offsets and types,
            # and in each region all 284 of their relocations reach the original's destinations.
            # 41 of them go through the candidate's own weak copies of 20 functions and vtables,
            # where the original references the same functions and vtables outside the unit.
            # Normal builds link the original object.
            Object(NonMatching, "Game/TGiCommandWindow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TGiRingChallenge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TGiScoreDisplay.cpp", cflags=cflags_game_cpp),
            # Game/ResultTask.cpp: of the original's 14 function bodies, 13 have byte-identical
            # counterparts. ResultTask::Init (USA 0x80203328, 0x118 bytes) has the original's size,
            # but 4 of its 70 words differ: the address of lbl_8057D6A0 and the format string's high
            # half swap r4 and r6, so the format string's low-half addi and the language index load
            # also come in the other order (the source comment has the details). The candidate also
            # carries 141 template and library bodies the original object lacks (140 weak; one local:
            # the CSD RCPtr<unsigned char>::Assign helper instance) with their vtables and type
            # records in .data (27 objects) and .sdata (17). Its .rodata has those templates' 21
            # strings besides the original's 15; one of them (0x20 bytes) lies at 0x8C, before the
            # two time strings, so in each region 4 of the 234 relocations of the 26 paired symbols
            # (the halves of DrawItems' loads of those strings) point 0x20 further than the
            # original's and the other 230 reach the original's destinations (38 of them through the
            # candidate's own weak copies of 16 functions and vtables, which the original references
            # outside the unit). Its .sbss is 1 byte against the split's 8, and its .sdata2 has the
            # original's first 0x64 bytes (the original pads to 0x68) but is writable (flags WA
            # against the original's A). The item tables, the .bss request and the vtable have the
            # original's bytes. Normal builds link the original object.
            Object(NonMatching, "Game/ResultTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80203890.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/NpcNameDisplay.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecSmallPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecWakka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GravityChangeCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GravitySignBoard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SpaceGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BackDrop.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0510CtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/HeavyDog0410CtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BlackBull0412CtrlUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ArkLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8026EE9C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialShadowRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialVacuumEgg.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialHealCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80275AC4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialKatana.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialOmochaoGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponSpecialSatelliteLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/WeaponAirBolt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ContainerSecret.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_80272BFC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_8027A5CC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BulletSatelliteLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/lbl_8054DB70.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ThrowContainer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Magma.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SetGenerator.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ThrowObject.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossRootTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossRender.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossAfterCtrl.cpp", cflags=cflags_game_cpp),
            # 19 of the 25 functions are identical in USA, Japan and PAL. Four differ only in the
            # order in which fn_8043F41C's arguments are set up, with the same instructions:
            # fn_801F1F60 (one instruction at another place) and fn_801F214C, fn_801F25E8 and
            # fn_801F266C (two each); they match when the library declares the status parameter as
            # u8, which costs the library's own fn_8043F41C three words. fn_801F2298 copies its
            # value to another register on entry (3 paired-differing words and 1 candidate-only
            # word of 26). fn_801F2770 lacks the original's second load of the table entry's stage
            # at the start of the loop body (1 original-only word of 153, and 13 branches whose
            # displacements span it). The candidate also emits weak copies of IAudio's destructor,
            # three empty functions and vtable, which the original's linker discarded. Data: the
            # bytes and relocations agree and the named objects sit at the original's offsets in
            # all regions; the original's .rodata and .sdata2 end in 1 and 4 alignment padding
            # bytes that the candidate lacks, the candidate's .data is 0x6C bytes larger (the
            # discarded vtable) and its .sdata2 is writable.
            Object(NonMatching, "Game/AudioGCN.cpp", cflags=cflags_game_cpp),
            # In each region the comparison with the original relocatable object excludes 46 extra
            # definitions of this build (37 weak copies and 9 local definitions that a link of this
            # object would discard). With them excluded the symbols, relocations and data match,
            # except that the original's .rodata, .data and .sdata2 end in 5, 4 and 3 alignment
            # padding bytes and its .sdata2 is allocatable only (A, where this build's is WA), and
            # .text differs in 4 words, all in the constructor of the task's object (USA (GUPE8P)
            # 0x8017956C, 165 words): in the argument setup of its first fn_800C7F7C call the
            # original holds the variables' pointer in r3 and computes the owner temporary's address
            # before the result's, where this build uses r5 and the other order. The normal link
            # uses the original object, which supplies the retained
            # shared_ptr<BossCharInfo>::operator->.
            Object(NonMatching, "Game/BossCharaColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Parachute.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EscapePlane.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/EscapePlaneRail.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/ElecCircuitExit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/fn_802C8308.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/TestNakazawa.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BossForceClear.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/UnkPackList_801702E4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/UnkRasterCache_802E0514.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/DebugDisp.cpp", cflags=cflags_game_cpp),
            Object(NonMatching, "Game/DebugDispCapsule.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DebugDispBox.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DebugDispLine.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DebugDispCylinder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/DebugDispSphere.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/UnkVertexFormats_800144C8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GiGameOver.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BDHologram.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/BDTrue.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CSD/fn_80360528.cpp", cflags=cflags_csd),
            # Current file system and its directory (original file name unknown).
            Object(Matching, "Game/CSD/fn_80361738.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/fn_80361A24.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/fn_80361CF8.cpp", cflags=cflags_csd),
            # Matching workaround: -sdata 0 and -use_lmw_stmw on. The target reaches lbl_805C0AF0
            # and lbl_805C0AF4 with absolute @ha/@l addressing (lis with lwz/addi), not
            # r13-relative small data (without -sdata 0 the unit is 69% matching), and saves its
            # callee-saved registers with lmw/stmw (without it 87%). Both flags are also set on
            # the CRI library units, such as its caller CRI/uty_tmr.c. Revisit when the original
            # unit's flags are known.
            Object(
                Matching,
                "Game/fn_803CC9D0.c",
                extra_cflags=["-sdata 0", "-use_lmw_stmw on"],
            ),
            # CRI middleware functions (MWSFD); the original source file names are not yet
            # established.
            Object(Matching, "Game/fn_80403E44.c"),
            # The units below that use -Cpp_exceptions on are those whose original object
            # carries extab/extabindex entries (C++ exception tables), plus Game/fn_8041583C.c,
            # the middle piece of a file whose other pieces carry them; the default is off.
            Object(
                Matching,
                "Game/fn_8040ABC8.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # Two-component vector helpers. Their length helper fn_8040CCEC, like fn_8040CF50
            # (Game/fn_8040CD74.cpp) and Game/fn_8041116C.cpp, calls std::sqrt(float) from MSL
            # <cmath>. One level of inlining keeps that call out of line, because std::sqrt's
            # body calls the inline sqrtf; plain -inline auto expands both into the helper. Each
            # object also carries weak copies of std::sqrt and sqrtf with their literals, which
            # the link discards in favour of the copies at 0x8000FEE4 and 0x8000FF04. Those
            # copies match <cmath> compiled with fp_contract on (cflags_base).
            Object(
                Matching,
                "Game/fn_8040CC5C.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # Three-component vector helpers, with the same flags as the two-component ones: the
            # length helper fn_8040CF50 calls std::sqrt(float) in the same way.
            Object(
                Matching,
                "Game/fn_8040CD74.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/fn_8040D044.cpp",
                # Matching workaround: the original saves its two callee-saved registers with
                # stmw/lmw, which this unit's code only gets when optimized for size with
                # -use_lmw_stmw; revisit when the original unit's flags are known.
                extra_cflags=["-Cpp_exceptions on", "-O4,s", "-use_lmw_stmw on"],
            ),
            Object(Matching, "Game/fn_8040D498.c"),
            Object(Matching, "Game/fn_8040D608.c"),
            Object(Matching, "Game/fn_8040D9D8.c"),
            Object(Matching, "Game/fn_8040DB6C.cpp"),
            # CRI middleware functions (MWSFD); the original source file names are not yet
            # established.
            Object(Matching, "Game/fn_8040E048.c"),
            # SonicUSA::System::Random. Matching workaround: -sdata 0 and -sdata2 0; the target
            # keeps its doubles in .rodata and its RTTI record and twist table in .data. Revisit
            # when the original unit's flags are known.
            Object(
                Matching,
                "Game/fn_8040EA90.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-sdata 0",
                    "-sdata2 0",
                ],
            ),
            # Interpolation helpers. Matching workaround: the target keeps its float constants in
            # .rodata (-sdata2 0); revisit when the original unit's flags are known.
            Object(
                Matching,
                "Game/fn_8040EFA4.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # Rotation and segment helpers (Matching workaround: float constants in .rodata,
            # -sdata2 0; revisit when the original unit's flags are known; <cmath> leaves the
            # double constants and statics of the inline std::sqrt/sqrtf and the weak copies
            # of the inline math functions and of operator*, which the link discards).
            Object(
                Matching,
                "Game/fn_8040F364.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # Motion integration (Matching workaround: float constants in .rodata, -sdata2 0;
            # revisit when the original unit's flags are known; <cmath> leaves the weak
            # sqrtf static locals, which the link discards).
            Object(
                Matching,
                "Game/fn_804103E8.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # The library code at 0x80410630-0x8042166C is built with one flag set (-O4,s,
            # -use_lmw_stmw on, -str reuse,readonly, -inline auto,level=1), taken as the
            # library's own build settings rather than per-unit workarounds. Game/fn_80410630.c,
            # Game/fn_8041116C.cpp, Game/fn_80411714.c, Game/fn_80413B30.c,
            # Game/fn_804157E8.cpp, Game/fn_8041583C.c, Game/fn_80415854.cpp and the later
            # NonMatching pieces of the control of motions (Game/fn_80416198.cpp,
            # fn_8041FD70.cpp, fn_8041FF0C.cpp, fn_80420308.cpp and fn_8042043C.cpp) and the
            # later units from Game/fn_80420724.cpp to Game/fn_804211CC.c carry it.
            # Game/fn_804110EC.c, Game/fn_804202B8.c and the empty functions Game/fn_8041FD6C.c,
            # Game/fn_8041FF08.c and Game/fn_80420438.c omit it: their objects are identical
            # with or without it.
            # Loader of packs of named nodes. Inlining is automatic but one level deep: the
            # recursive node functions expand once, as in the original (with unlimited depth
            # fn_80410C7C grows from 0xC4 to 0x304 bytes).
            Object(
                Matching,
                "Game/fn_80410630.c",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # Replaceable memory functions of the library code at 0x80410630-0x8042166C.
            Object(Matching, "Game/fn_804110EC.c", extra_cflags=["-Cpp_exceptions on"]),
            # Transform helpers over the current matrix stack: a C++ unit of the library, built
            # with the MSL headers for <cmath> and the library's flag set. The original keeps
            # the functions in definition order; the deferred inlining of cflags_game_cpp emits
            # them in reverse order and moves the 1.0f .sdata2 literal after the doubles (0x34
            # bytes instead of 0x30).
            Object(
                Matching,
                "Game/fn_8041116C.cpp",
                cflags=[*cflags_base, *msl_includes],
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # All 100 motion-control functions have source in USA (GUPE8P), Japan (GUPJ8P)
            # and PAL (GUPP8P). Keep the five Matching fragments separate. The seven fragments
            # below retain original-object fallbacks; per-function comparisons by literal
            # contents do not establish whole-object matching or behavioral equivalence.
            # Their section sizes and alignments have the same residuals in all three regions.
            # MWCC's writable .sdata2 flag is normalized separately from literal contents,
            # alignment and placement; it is not itself a reason to mark a unit NonMatching.
            # fn_804157E8: both bodies and their exception tables agree. The source .sdata is
            # 4 bytes and .sbss is 0x14 bytes, each four bytes shorter than the padded original.
            # Its zero literal is local, while other original fragments reference that pool slot.
            Object(
                NonMatching,
                "Game/fn_804157E8.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # Thirteen of fourteen bodies agree by literal contents. In the direct player loop
            # of fn_80415EA4, ten words differ: player/counter register assignments and the
            # offset register's zero initialization. The exception tables agree. The source
            # emits a 28-byte weak vector assignment and a 12-byte literal pool versus 8 bytes
            # in the original; the extra zero and displaced epsilon/one loads remain distinct.
            Object(
                NonMatching,
                "Game/fn_80415854.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # All 67 bodies are present; 32 agree by literal contents and 35 retain instruction
            # differences. These include branches, address formation, register allocation,
            # scheduling and stack layout, not a register-only residual. fn_804175C8 has a
            # 0x80-byte frame versus the original's 0x90 and retains its conditionally assigned
            # reference local; the precondition for reading it remains unproved.
            # Four callbacks retain the native uninitialized-result paths with different storage:
            # fn_8041DBD4 keeps a 0xC0 frame, but the result is at r1+0x38 versus original r1+0x08.
            # fn_8041E124 uses a 0x40 frame versus original 0x50; both results are at r1+0x14.
            # fn_8041ED8C keeps a 0xD0 frame, but the result is at r1+0x38 versus original r1+0x08.
            # fn_8041F290 uses a 0x90 frame versus original 0xA0, with its result at r1+0x08
            # versus original r1+0x2C. These storage effects remain NonMatching.
            # The 11-entry switch table occupies 0x2C bytes versus the original's padded 0x30;
            # the three strings occupy 0x42 versus 0x48. The source .sdata2 is 0x30 versus 0x20,
            # with shared literals now local and a different order. A 28-byte weak vector
            # assignment is also emitted. The 14 differing extab bytes encode saved-GPR
            # counts; its size remains 0x1D8. All 59 extabindex entries keep the function names
            # and extab offsets, with size fields reflecting changed bodies (0x2C4 bytes total).
            Object(
                NonMatching,
                "Game/fn_80416198.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # fn_8041FED0 agrees. The 0x160-byte rotation callback fn_8041FD70 differs in
            # 28 instruction words by literal contents (15 by longest common subsequence):
            # conversion/stack loads and matrix-stack address loads have a different schedule.
            # Its exception tables agree; the source emits 0x10 bytes of local angle/conversion
            # literals where the original references the central fragment's shared pool.
            Object(
                NonMatching,
                "Game/fn_8041FD70.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # All three bodies and exception tables agree. The source additionally emits the
            # 28-byte weak vector assignment. Its 2.0f literal has the original contents, but
            # .sdata2 is eight-aligned rather than four-aligned; the original slot begins four
            # bytes past an eight-byte boundary in the complete file's pool.
            Object(
                NonMatching,
                "Game/fn_8041FF0C.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # Both bodies agree by literal contents and the exception tables agree. The source
            # emits four bytes for 1.0f; the original reads the shared pool owned by fn_80415854.
            Object(
                NonMatching,
                "Game/fn_80420308.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # All five bodies agree by literal contents, including the 0x80-byte initializer.
            # The 0x220-byte BSS layout, constructor entry and exception tables agree. The source
            # emits two four-byte weak default constructors and eight bytes of local zero/one
            # literals; the original reads those literals from the earlier fragments' pool.
            Object(
                NonMatching,
                "Game/fn_8042043C.cpp",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # The middle piece of the control of motions (see Game/fn_804157E8.cpp
            # above); it takes the same flags as the other two pieces.
            Object(
                Matching,
                "Game/fn_8041583C.c",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            Object(Matching, "Game/fn_8041FD6C.c"),
            Object(Matching, "Game/fn_8041FF08.c"),
            Object(Matching, "Game/fn_804202B8.c"),
            Object(Matching, "Game/fn_80420438.c"),
            # Support code of the same library after the quaternion helpers: the start-up and
            # shut-down wrappers with a name registry and the ARAM transfers and allocator. The
            # byte reversal between them (Game/fn_804210E4.c) is in the USA-only list above.
            Object(
                Matching,
                "Game/fn_80420C30.c",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            Object(
                Matching,
                "Game/fn_804211CC.c",
                extra_cflags=[
                    "-Cpp_exceptions on",
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,level=1",
                ],
            ),
            # All eleven bodies and data/exception records match by contents. The base-command
            # destructor and command delete precede their original positions; text and
            # exception-index ordering remain different.
            Object(NonMatching, "Game/EffectObject.cpp", cflags=cflags_effect),
            Object(Matching, "Game/EffectArranger.cpp", cflags=cflags_effect),
            # The node updater retains 23 cursor-register differences. Spawning has 420 source
            # words versus 418 original words in each region: two source-only construction-result
            # copies, 109 paired register-operand differences and one branch displacement difference
            # make 112 aligned differences. Positionally, 359 of the first 418 words differ after
            # masking relocations. Its second protected EH PC is 0x144 versus 0x140.
            # The cleanup function and node RTTI/vtable also occupy different linked positions.
            Object(NonMatching, "Game/EffectParticle.cpp", cflags=cflags_effect),
            # The node updater retains 21 register-word differences; spawning retains 66
            # register-word differences, with equal 1464-byte bodies.
            # Node RTTI/vtable and allocation-cleanup placement differ from the original.
            Object(NonMatching, "Game/EffectRay.cpp", cflags=cflags_effect),
            Object(Matching, "Game/gcaxSndMemory.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/fn_8043B25C.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/fn_8043D7B4.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/fn_8043E2B4.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/fn_8043FB58.c", cflags=cflags_game_gcax),
        ],
    },
    DolphinLib(
        "os",
        [
            Object(Matching, "dolphin/OSAlarm.c"),
            Object(Matching, "dolphin/OSCache.c"),
            Object(Matching, "dolphin/OSError.c"),
            Object(Matching, "dolphin/OSContext.c"),
            Object(Matching, "dolphin/OSArena.c"),
            Object(Matching, "dolphin/OSAudioSystem.c"),
            Object(Matching, "dolphin/OSSync.c"),
            Object(Matching, "dolphin/OSInterrupt.c"),
            Object(Matching, "dolphin/OSMemory.c"),
            Object(Matching, "dolphin/OSReboot.c"),
            Object(Matching, "dolphin/OSResetSW.c"),
            Object(Matching, "dolphin/OSRtc.c"),
            Object(Matching, "dolphin/OSReset.c"),
            Object(Matching, "dolphin/db.c"),
            Object(Matching, "dolphin/OS.c"),
            Object(Matching, "dolphin/OSAlloc.c"),
            Object(Matching, "dolphin/OSExec.c"),
            # Matching workaround: -char signed. OSFatal sign-extends the characters of its message
            # (extsb); the SDK default -char unsigned makes the same source load them with lbz. Revisit
            # when the library's real compiler flags are known.
            Object(Matching, "dolphin/OSFatal.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/OSFont.c"),
            Object(Matching, "dolphin/OSLink.c"),
            Object(Matching, "dolphin/OSMutex.c"),
            Object(Matching, "dolphin/OSThread.c"),
            Object(Matching, "dolphin/OSTime.c"),
            Object(Matching, "dolphin/__start.c"),
            Object(Matching, "dolphin/__ppc_eabi_init.c"),
        ],
        cflags=cflags_sdk_rev2,
    ),
    DolphinLib(
        "card",
        [
            Object(Matching, "dolphin/CARDBios.c"),
            Object(Matching, "dolphin/CARDBlock.c"),
            Object(Matching, "dolphin/CARDDir.c"),
            Object(Matching, "dolphin/CARDRdwr.c"),
            Object(Matching, "dolphin/CARDCheck.c"),
            Object(Matching, "dolphin/CARDMount.c"),
            Object(Matching, "dolphin/CARDFormat.c"),
            # Matching workaround: -char signed for this unit only (the rest of the library is
            # unsigned char). With unsigned char, __CARDCompareFileName and __CARDGetFileNo lose
            # the extsb of the char comparisons. Revisit if the original per-file flags are found.
            Object(Matching, "dolphin/CARDOpen.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/CARDCreate.c"),
            Object(Matching, "dolphin/CARDRead.c"),
            Object(Matching, "dolphin/CARDWrite.c"),
            Object(Matching, "dolphin/CARDDelete.c"),
            Object(Matching, "dolphin/CARDStat.c"),
            Object(Matching, "dolphin/CARDUnlock.c"),
            Object(Matching, "dolphin/CARDNet.c"),
        ],
    ),
    DolphinLib(
        "ax",
        [
            Object(Matching, "dolphin/AX.c"),
            Object(Matching, "dolphin/AXAlloc.c"),
            Object(Matching, "dolphin/AXAux.c"),
            Object(Matching, "dolphin/AXCL.c"),
            Object(Matching, "dolphin/AXOut.c"),
            Object(Matching, "dolphin/AXSPB.c"),
            Object(Matching, "dolphin/AXVPB.c"),
            Object(Matching, "dolphin/AXProf.c"),
            Object(Matching, "dolphin/AXComp.c"),
            Object(Matching, "dolphin/DSPCode.c"),
        ],
    ),
    DolphinLib(
        "axfx",
        [
            Object(Matching, "dolphin/reverb_hi.c"),
            Object(Matching, "dolphin/reverb_std.c"),
            Object(Matching, "dolphin/chorus.c"),
            Object(Matching, "dolphin/delay.c"),
            Object(Matching, "dolphin/axfx.c"),
        ],
    ),
    DolphinLib(
        "mix",
        [
            Object(Matching, "dolphin/mix.c"),
        ],
    ),
    DolphinLib(
        "dsp",
        [
            Object(Matching, "dolphin/dsp.c"),
            Object(Matching, "dolphin/dsp_debug.c"),
            Object(Matching, "dolphin/dsp_task.c"),
        ],
    ),
    DolphinLib(
        "si",
        [
            Object(Matching, "dolphin/SIBios.c"),
            Object(Matching, "dolphin/SISamplingRate.c"),
        ],
    ),
    DolphinLib(
        "dvd",
        [
            Object(Matching, "dolphin/dvderror.c"),
            Object(Matching, "dolphin/dvdlow.c"),
            # Matching workaround: -char signed on dvdfs.c, dvdidutils.c and fstload.c. They sign-extend
            # char values (extsb); the SDK default -char unsigned gives the unsigned load instead.
            # Revisit when the library's real compiler flags are known.
            Object(Matching, "dolphin/dvdfs.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/dvd.c"),
            Object(Matching, "dolphin/dvdqueue.c"),
            # Matching workaround: -char signed, as above.
            Object(Matching, "dolphin/dvdidutils.c", extra_cflags=["-char signed"]),
            Object(Matching, "dolphin/dvdFatal.c"),
            # Matching workaround: -char signed, as above.
            Object(Matching, "dolphin/fstload.c", extra_cflags=["-char signed"]),
        ],
    ),
    DolphinLib(
        "base",
        [
            Object(Matching, "dolphin/PPCArch.c"),
        ],
    ),
    DolphinLib(
        "mtx",
        [
            Object(Matching, "dolphin/mtx.c"),
            Object(Matching, "dolphin/mtx44.c"),
        ],
    ),
    DolphinLib(
        "exi",
        [
            # Matching workaround: -schedule off for EXIBios only. With scheduling on, about 2.2k
            # of its disassembly lines differ. Revisit when the original library build flags
            # are known.
            Object(Matching, "dolphin/EXIBios.c", extra_cflags=["-schedule off"]),
            Object(Matching, "dolphin/EXIUart.c"),
        ],
    ),
    DolphinLib(
        "amcstubs",
        [
            Object(Matching, "dolphin/AmcExi2Stubs.c"),
        ],
    ),
    DolphinLib(
        "odenotstub",
        [
            Object(Matching, "dolphin/odenotstub.c"),
        ],
    ),
    DolphinLib(
        "OdemuExi2",
        [
            # Matching workaround: GC/1.2.5 with -inline deferred,noauto for this unit only. This
            # older compiler version schedules epilogues as the original does, and deferred
            # inlining emits the functions in reverse source order with no auto-inlining, as in the
            # original object. Revisit when the original OdemuExi2 library build flags are known.
            Object(
                Matching,
                "dolphin/DebuggerDriver.c",
                mw_version="GC/1.2.5",
                extra_cflags=["-inline deferred,noauto"],
            ),
        ],
    ),
    {
        "lib": "PowerPC_EABI_Support",
        "mw_version": config.linker_version,
        "cflags": cflags_eabi,
        "objects": [
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/CPlusLibPPC.cp"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/ptmf.c"),
            Object(
                Matching,
                "PowerPC_EABI_Support/Runtime/Src/NMWException.cp",
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_acos.c"),
            Object(
                Matching,
                "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_acos.c",
            ),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_rem_pio2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_atan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ceil.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_copysign.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_cos.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_floor.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_frexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_ldexp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_modf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_sin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/s_tan.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ansi_files.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Src/ansi_fp.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/arith.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/bsearch.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/buffer_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/char_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/critical_regions.gamecube.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/ctype.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/extras.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/file_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/FILE_POS.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/locale.c"),
            # Matching workaround: -inline noauto. At the library's default setting
            # is_utf8_complete is also inlined into mbtowc (0x1C4 bytes instead of 0x120); the
            # original keeps it out of line. Revisit when the original unit's flags are known.
            Object(
                Matching,
                "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mbstring.c",
                extra_cflags=["-inline noauto"],
            ),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/mem_funcs.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/direct_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/errno.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/printf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/qsort.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/scanf.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/signal.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/string.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/float.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtold.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/strtoul.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/wchar_io.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Src/uart_console_io_gcn.c"),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__va_arg.c"),
        ],
    },
    DolphinLib(
        "vi",
        [
            Object(Matching, "dolphin/vi.c"),
        ],
    ),
    DolphinLib(
        "pad",
        [
            Object(Matching, "dolphin/Pad.c"),
        ],
    ),
    DolphinLib(
        "ai",
        [
            Object(Matching, "dolphin/ai.c"),
        ],
    ),
    DolphinLib(
        "ar",
        [
            Object(Matching, "dolphin/ar.c"),
            Object(Matching, "dolphin/arq.c"),
        ],
    ),
    DolphinLib(
        "gx",
        [
            Object(Matching, "dolphin/GXInit.c"),
            Object(Matching, "dolphin/GXFifo.c"),
            Object(Matching, "dolphin/GXAttr.c"),
            Object(Matching, "dolphin/GXMisc.c"),
            Object(Matching, "dolphin/GXGeometry.c"),
            Object(Matching, "dolphin/GXFrameBuf.c"),
            Object(Matching, "dolphin/GXLight.c"),
            Object(Matching, "dolphin/GXTexture.c"),
            Object(Matching, "dolphin/GXBump.c"),
            Object(Matching, "dolphin/GXTev.c"),
            Object(Matching, "dolphin/GXPixel.c"),
            Object(Matching, "dolphin/GXDisplayList.c"),
            Object(Matching, "dolphin/GXTransform.c"),
            Object(Matching, "dolphin/GXPerf.c"),
        ],
        cflags=cflags_sdk_rev2,
    ),
    {
        # CRI middleware units that are identical and split in every region.
        "lib": "CRI",
        "mw_version": config.linker_version,
        "cflags": cflags_game,
        "objects": [
            Object(
                Matching,
                "CRI/cftcoladj.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/cft_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/cmptime.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/memcpyd.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/memsetd.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mps_dec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mps_del.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mps_get.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mps_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_deli.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_emp.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_err.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_frm.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_get.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_bdec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_cdec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_dec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: one word in mpvhdec_DecSeqUdsc, the operand order of the position add
            # (original `add r26,r24,r25`, buf + i; this source `add r26,r25,r24`).
            Object(
                NonMatching,
                "CRI/mpv_hdec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: MPVMC08_OneRefH2_TuneC, 251 words (0x35C bytes against 0x3EC). The
            # original loads the masks once at entry, needs no stack frame, packs with 24 rlwimi
            # and loads case 3's first word byte-reversed (lwbrx); this C has masks per case,
            # saves r30/r31 and uses 16 rlwimi and no lwbrx. The original unrolls two rows per
            # iteration in all four cases, this C in two of them.
            Object(
                NonMatching,
                "CRI/mpv_mc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred. The table generators are emitted in reverse
            # source order. Revisit if the original unit's compiler flags are found.
            Object(
                Matching,
                "CRI/mpv_vlc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/mpvabdec.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/muldiv.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/uty_ppc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/muldivr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/uty_tmr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/rna_res.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: sfxcnv_CropFrm, 28 of 42 words: the same instructions and relocations in a
            # different order and with different registers (the original loads the plane height
            # before the buffer); the other 8 functions match.
            Object(
                NonMatching,
                "CRI/sfx_set.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: sfxcnv_ChkCompoByCbFunc, 180 of 1065 words, registers only (the same
            # instructions, order and relocations): sfx and dst are in r29 and r31 instead of r31
            # and r29, the inlined field-split and table-builder flags take other registers, and
            # two table-type loads swap r0 and r3 with their flags. The other 10 functions and
            # .rodata match.
            Object(
                NonMatching,
                "CRI/sfx_cnv.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfx_inf.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfx_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: SFXA_Create, 12 of 36 words: the same instructions and relocation
            # targets in another order: the high half of sfxa_work's address (lis) is formed
            # before the first store instead of after the second, and 255 is loaded before the
            # store of 100 instead of after it, so the constants take other registers; the other 7
            # functions and the .bss layout match.
            Object(
                NonMatching,
                "CRI/sfx_alp.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfx_zmv.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfx_sud.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sud_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: MSL's <math.h> in place of include/libc. MSL's inline sqrtf has
            # static double constants: they are the first, weak .rodata objects, and with them MWCC
            # loads DCT_AcInit's double literals each with its own lis/lfd pair instead of through
            # one pooled .rodata base. include/libc's sqrtf has no static constants (with it
            # DCT_AcInit differs in 59 of 64 words). Revisit when include/libc/math.h's sqrtf gets
            # the static constants for every unit that includes it.
            Object(
                Matching,
                "CRI/dct_ac.c",
                cflags=[*cflags_base, *msl_includes],
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/dct_ver.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/dct_fsri.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/rna_err.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_pl2.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred. fn_803FE96C expands fn_803FEA5C, which is
            # emitted after it; without the flag the functions come out in source order (fn_803FEA5C
            # at 0x0, the original has SFTMR_AddTsum there). Revisit when the library's real
            # compiler flags are known.
            Object(
                Matching,
                "CRI/sfd_tmr.c",
                extra_cflags=[
                    "-inline auto,deferred",
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_bahx.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_baif.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_amp.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_bau.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # ADXB_ExecOneAdx differs in 4 words: the sample offset of the Pro Logic II loop is in r29
            # where the original has r24 (same instructions otherwise).
            Object(
                NonMatching,
                "CRI/adx_bsc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_bsps.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_bwav.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_crs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_dcd.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_errs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_fsvr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_gc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_inis.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_insh.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_rnaa.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_mgc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_sugc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_dcd3.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: ADX_DecodeSte4AsSte (115 of 152 words differ) and ADX_DecodeSte4AsMono
            # (137 of 188) have the original's instructions (the same opcode counts and
            # relocations) in other registers and order; ADX_DecodeSte4AsSte also saves one
            # callee-saved register more (r18). The other two functions match.
            Object(
                NonMatching,
                "CRI/adx_dcd5.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_fini.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_fcch.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline noauto, so only the functions declared inline are expanded; revisit
            # when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_fs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline noauto",
                ],
            ),
            # NonMatching: cvFsGetFileSize differs in 14 words (two registers swapped).
            Object(
                NonMatching,
                "CRI/cri_cvfs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_xpnd.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_lsc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_sje.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline noauto, so only the helpers declared inline are expanded; revisit
            # when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_stmc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline noauto",
                ],
            ),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_tlk.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_tlk2.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                NonMatching,
                "CRI/adx_tsvr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/adx_sfa.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/adx_sjd.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            # NonMatching: mwsffrm_AnalySofdecHeader, 17 of 118 words: the handle and the Sofdec
            # header object have r30 and r31 exchanged, and the original copies the handle into its
            # register one prologue slot later. Every other function the original object keeps is
            # byte-identical.
            Object(
                NonMatching,
                "CRI/mwsfdfrm.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline noauto on mwsfdsfx.c. The original keeps the conversion
            # helper (fn_80403520) and the tag reader (mwsftag_GetAinfFromSj) out of line, while
            # the small helpers written as static inline functions are expanded; automatic
            # inlining expands the first two into their callers (fn_804035A8 0x80 bytes instead
            # of 0x30, MWSFTAG_UpdateTagInf 0x20C instead of 0xB8). Revisit when the library's
            # real compiler flags are known.
            # NonMatching, USA raw differing words per function: MWSFSFX_CnvFrmInfToSfx 12 of 231;
            # the other functions are exact. 7 words are in the YCC plane block: the original
            # loads plane 1's buffer before its pitch (this build loads the pitch first for all
            # three planes, as the original does for planes 0 and 2) and gives r5 to the luma
            # pitch and r4 to the halved height (this build the other way round). 5 are string
            # offsets: the original pools the function's four error texts in the reverse of their
            # order of use. Per-switch inline helpers, function-local static texts and named
            # static texts declared in their order of use keep that order; only declaring named
            # texts in the reverse order reproduces it.
            Object(
                NonMatching,
                "CRI/mwsfdsfx.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline noauto",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdply.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching, USA raw differing words per function (branch displacements included;
            # data, rodata and bss match): mwSfdDestroy, MWSFCRE_ResetSfdHn, mwsfcre_MallocRfb,
            # MWSFCRE_SetSupplySj and mwPlyCalcWorkCprmSfd exact; mwsfcre_MallocCompoWork 69 of
            # 177 and mwPlyCreateSofdec 116 of 1037, register colouring only (the handle and the
            # creation parameters take different callee-saved registers); mwPlyCalcWorkSfd 13 of
            # 119, register colouring and the order of the last two additions; mwsfcre_CreateSfd
            # is 12 words short (908 of 920) and at objdiff row alignment 44 rows differ (32
            # register, 12 other): the original keeps the allocator's negative size test in the
            # 0x4000 and 0x700 allocations (10 words), plus one additional branch in each of
            # its two ADXT type-4 arms. The explicit type-4 comparisons are reproduced.
            Object(
                NonMatching,
                "CRI/mwsfdcre.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdrna.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdsst.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdlib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/fn_8040305C.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdsl.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Matching workaround: -inline auto,deferred on mwsfdset.c and mwsfdsvr.c. Without it
            # mwPlyGetSfdHn is 80 bytes instead of 84 (18 differing words) and mwSfdExecDecSvrHndl
            # differs by 4 words. Revisit when the library's real compiler flags are known.
            Object(
                Matching,
                "CRI/mwsfdset.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdsvr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/fn_80408680.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: 4 of 7 functions match; the .rodata and .bss bytes match. The paired-single converters
            # are C with asm statements only for GQR4 and the paired-single adds, merges and quantised stores; all
            # their raw words differ: cnvDynamicYcc420plnToArgb8888 is 0x50C bytes (original 0x5C8, 370 words) and
            # cnvStaticYcc420plnToArgb8888 0x498 (original 0x508, 322 words). The static converter's plane and
            # table loads come in the same order as the original's relative to dcbz and the stores; in the dynamic
            # one the compiler keeps the chroma table values of pixel rows 0 and 2 for rows 1 and 3, where the
            # original loads 3 and 5 of them again. CFT_Ycc420plnToArgb8888Init differs in 9 of 63 words (f6, f7
            # and f8 rotate).
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                NonMatching,
                "CRI/cftyp422_ppc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            # NonMatching: 3 of 4 functions match. cnvDynamicYcc420plnToA256UserTable differs in 137 of 139
            # words (same size): the original advances a separate register per tile row (ywidth - 4 computed
            # in the inner loop and copied, the +4 of each row kept as its own addi) and saves r25-r31 with
            # stmw in a 48-byte frame; ours walks one pointer by ywidth per row, reads the samples at
            # negative offsets and saves four registers in a 32-byte frame.
            # Matching workaround: -inline auto,deferred. MWCC emits the functions (and lays out .bss) in
            # reverse source order. Revisit if the original unit's compiler flags are found.
            Object(
                NonMatching,
                "CRI/cftfx.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdrsc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdsvm.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwstm.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mcp_not.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_m2v.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mwsfdsee.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/fn_80403E4C.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/rna_crs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: AXRNA_SetPlaySw, 1 of 99 words: the add that forms the voice's end
            # address has its source operands in the other order (original `add r8,r7,r8`,
            # loop + last; this source `add r8,r8,r7`); the other 22 functions match.
            Object(
                NonMatching,
                "CRI/ax_rna.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_cmc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_con.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # sfadxt_ExecServerSub 62 differing words, sfadxt_ExcludeHdr 38 (same sizes,
            # registers only: the parameters sfd / data take other saved registers).
            Object(
                NonMatching,
                "CRI/sfd_adxt.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_aoap.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_see.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # SFD_SetCond: 8 differing words (r28/r31 swapped between the handle pointer and the
            # shifted condition index).
            Object(
                NonMatching,
                "CRI/sfd_set.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                NonMatching,
                "CRI/sfd_tim.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_trn.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: all 39 functions are written and 27 are identical. With equal sizes, raw
            # words differ in SFMPV_AddRead (2 of 71), SFMPV_Destroy (40 of 68), SFMPV_Create
            # (61 of 156), sfmpv_SetFrmPara (25 of 156), sfmpv_IsSkip (7 of 268) and
            # sfmpv_ExecServerSub (78 of 263). The sizes differ in these (original / source words,
            # raw words differing by position, then the larger length minus the longest common
            # subsequence of words): SFMPV_Stop (4 / 2, 4, 2), sfmpv_InitInf (228 / 229, 145, 19),
            # sfmpv_GoDdelim (164 / 163, 91, 51), fn_803F5134 (338 / 353, 346, 236),
            # sfmpv_DecodePicAtr (702 / 699, 495, 97) and sfmpv_Concat (210 / 201, 76, 13). The
            # original sfmpv_Concat tests the time difference against zero again after the clamp and
            # compares a status (0, or -1 after a failed sample count read) with -1 before it
            # discards the end codes; ours returns directly when the sample count cannot be read.
            # The original SFMPV_Stop loads the driver handle and compares it with zero without
            # using the result; ours does neither. In SFMPV_AddRead the original loads the used flag
            # before it computes the frame record's address; ours computes the address first.
            # sfmpv_SetFrmPara differs in registers and scheduling only (the same instructions): the
            # registers of the picture width and height and the order of their rounding steps, and
            # the registers and order of the plane size products and of the load of the first
            # reference frame's buffer.
            # sfmpv_IsSkip has r0 and r3 exchanged between picstat and the result of the picture
            # state test. The original sfmpv_DecodePicAtr loads the work pointer from the handle
            # again before the PTS lookup and the stream information, and copies the bit rate, the
            # VBV buffer size and the picture time into further registers; ours keeps one work
            # pointer there and uses the values where they are. The register assignment differs in
            # SFMPV_Destroy, SFMPV_Create and sfmpv_ExecServerSub. Beyond that, the original
            # SFMPV_Destroy interleaves an mr, a lis and an addi with the register saves, while
            # ours places them after the saves, the original SFMPV_Create saves r29 before the
            # addi of the .bss base where ours saves it after, and one compare in
            # sfmpv_ExecServerSub is cmpwi where the original has cmplwi.
            # Deferred inlining: the original .bss holds the variables in the reverse of their
            # declaration order (sfmpv_discard_wsiz first, sfmpv_work last), as a deferred compile
            # lays them out; without it they come out in the order of first use (sfmpv_para first)
            # and SFMPV_Init, SFMPV_Destroy, SFMPV_Create and SFD_SetMpvParaTbl differ.
            Object(
                NonMatching,
                "CRI/sfd_mpv.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_mpvf.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_ply.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_buf.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # SFHDS_SetHdr: 11 differing words (register choice for result).
            Object(
                NonMatching,
                "CRI/sfd_hds.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # SFPTS_ReadPtsQue: 11 differing words at matching offsets from conditional success-branch
            # layout in the found tests and an extra queue-index copy.
            Object(
                NonMatching,
                "CRI/sfd_pts.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: the seven little-endian 32-bit readers (SFH_AnlyElemSmpHz,
            # SFH_AnlyMaxFrmNum, SFH_AnlyMaxPlyLenVid, SFH_AnlyMaxPlyLenAud, SFH_AnlyPackSiz,
            # SFH_AnlyHdrSiz and SFH_AnlyByteRate) store the swapped word with stwbrx where the
            # original has a rlwinm/rlwimi chain and a plain stw: the original is 87/39/44 words
            # where ours is 83/35/40. Compared in order, each differs in 6 words: 2 replaced (the
            # load's destination register and the first rlwinm against stwbrx) and 4 original-only
            # (the three rlwimi and the stw). The other 29 functions match.
            # Why: after register allocation MWCC turns a `stw` at offset 0 into `stwbrx` when the
            # stored register is built in the same basic block by the four-lane rlwinm/rlwimi swap
            # of one source register that is not redefined before the store. Why the original's
            # store was not folded is not established; one possibility is that the store was in a
            # different block when the fold ran. The original's loaded word is also in r6 where
            # ours takes r5 (r4 in SmpHz), the register of the header pointer (of the stream id in
            # SmpHz), so that register may have stayed live past the load in the original.
            Object(
                NonMatching,
                "CRI/sfh_main.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_mem.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_uo.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_vom.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_tst.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sfd_lib.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # sfmps_DecodeOneUnit: 16 differing words (register and base choice for the syshd
            # stores).
            Object(
                NonMatching,
                "CRI/sfd_mps.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/mpv_umc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # NonMatching: MPVMC16_OneRef4p_TuneC differs in 106 of 139 words (registers and order).
            Object(
                NonMatching,
                "CRI/mpv_mcy.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(Matching, "CRI/lsc_err.c", extra_cflags=["-sdata 0"]),
            Object(Matching, "CRI/lsc_crs.c"),
            # Matching workaround: -inline auto,deferred. MWCC then emits the functions (and lays out .bss) in
            # reverse order, as the original has them; revisit when the original unit's flags are found.
            Object(
                Matching,
                "CRI/lsc.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                    "-inline auto,deferred",
                ],
            ),
            # The build string lives in .rodata (-str readonly).
            Object(
                Matching,
                "CRI/lsc_ini.c",
                extra_cflags=["-sdata 0", "-sdata2 0", "-str readonly"],
            ),
            Object(
                Matching,
                "CRI/lsc_svr.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sj_crs.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # The two-part error messages need the readonly string pool.
            Object(
                Matching,
                "CRI/sj_mem.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sj_rbf.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sj_uni.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sj_utl.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/sj_err.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            Object(
                Matching,
                "CRI/svm.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # Const pointer data stays out of small data (-sdata2 0).
            Object(
                Matching,
                "CRI/mfci.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
            # String literals live in .rodata (-str readonly).
            Object(
                Matching,
                "CRI/gcci.c",
                extra_cflags=["-sdata 0", "-str readonly", "-use_lmw_stmw on"],
            ),
            Object(
                Matching,
                "CRI/gcci_sub.c",
                extra_cflags=[
                    "-sdata 0",
                    "-sdata2 0",
                    "-str readonly",
                    "-use_lmw_stmw on",
                ],
            ),
        ],
    },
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


# Progress categories (decomp.dev). Every configured unit belongs to exactly one
# top-level category (game, renderware, cri, sdk, runtime). Game units may also carry a
# subtag (csd, stlib, gcax) that overlaps "game". Categories cover only the configured
# source units; original code without a configured unit belongs to no category, so the
# labels say so. categorize_object below assigns these categories; the libraries above
# carry no progress_category of their own.
config.progress_categories = [
    ProgressCategory("game", "Game code (configured units)"),
    ProgressCategory("renderware", "RenderWare (configured units)"),
    ProgressCategory("cri", "CRI middleware, ADX/Sofdec (configured units)"),
    ProgressCategory("sdk", "Dolphin SDK (configured units)"),
    ProgressCategory("runtime", "CodeWarrior runtime, MSL/MetroTRK (configured units)"),
    ProgressCategory("csd", "Chao CSD UI library (subset of game code)"),
    ProgressCategory(
        "stlib", "Sonic Team middleware and effect library (subset of game code)"
    ),
    ProgressCategory("gcax", "Sega GameCube AX sound library (subset of game code)"),
]

# USA DOL address ranges [start, end) of the src/Game units that are not core game
# code, taken from the split layout. A unit is placed by the .text start address that
# config/GUPE8P/splits.txt gives it, so renaming or merging a unit keeps its category.
# CRI ADX/Sofdec objects that sit under src/Game:
CRI_ADDRESS_RANGE = (0x803B61F0, 0x8040ABC8)
# Sonic Team middleware, from Sonicteam::System::Heap (Game/fn_8040ABC8.cpp) up to the
# gcax library: Sonicteam::System::Peripheral, SonicUSA::System::Random, the stMtn*
# motion API and, for most of the range, the Effect::System and Effect::RW3 effect
# library (EffectManager, EffectParticle, EffectRay, EffectLocus, the EffCmd*Exec
# commands and their RW3 renderers):
STLIB_ADDRESS_RANGE = (0x8040ABC8, 0x8043AA7C)
# Sega's GameCube AX sound library (gcaxSndMemory.c and the gcax* units after it):
GCAX_ADDRESS_RANGE = (0x8043AA7C, 0x80440410)


def read_text_start_addresses(splits_path: Path) -> Dict[str, int]:
    """Map each unit name in a splits.txt to the start address of its .text split."""
    text_starts: Dict[str, int] = {}
    unit_name = None
    for line in splits_path.read_text(encoding="utf-8").splitlines():
        # Unit headers are unindented "name:" lines; their sections are indented.
        if line and not line[0].isspace() and line.endswith(":"):
            unit_name = line[:-1]
            continue

        text_match = re.match(r"\s+\.text\s+start:0x([0-9A-Fa-f]+)", line)
        if unit_name is not None and text_match is not None:
            text_starts[unit_name] = int(text_match.group(1), 16)
    return text_starts


# The ranges above are USA addresses, so every region categorises by the USA splits.
USA_TEXT_START_ADDRESSES = read_text_start_addresses(
    Path("config") / "GUPE8P" / "splits.txt"
)


def categorize_object(unit_name: str) -> List[str]:
    """Return the progress categories of a unit from its unit name.

    rw/, CRI/, dolphin/ and the runtime directories are matched by path, Game/CSD by
    path, and the other Game units by their USA .text start address, so a new or
    renamed unit needs no category edit as long as it keeps that layout.
    """
    # Path prefix -> top-level category (checked in order)
    prefix_categories = [
        ("rw/", "renderware"),
        ("CRI/", "cri"),
        ("dolphin/", "sdk"),
        ("PowerPC_EABI_Support/", "runtime"),  # MSL C/C++, Runtime, MetroTRK
        ("Runtime.PPCEABI.H/", "runtime"),
    ]
    for prefix, category in prefix_categories:
        if unit_name.startswith(prefix):
            return [category]

    # Everything else lives in src/Game and is game code unless it is middleware.
    if unit_name.startswith("Game/CSD/"):
        # Chao::CSD UI library (csd*.cpp __FILE__ strings, Chao::CSD RTTI names)
        return ["game", "csd"]

    address = USA_TEXT_START_ADDRESSES.get(unit_name)
    if address is not None:
        if CRI_ADDRESS_RANGE[0] <= address < CRI_ADDRESS_RANGE[1]:
            return ["cri"]
        if STLIB_ADDRESS_RANGE[0] <= address < STLIB_ADDRESS_RANGE[1]:
            return ["game", "stlib"]
        if GCAX_ADDRESS_RANGE[0] <= address < GCAX_ADDRESS_RANGE[1]:
            return ["game", "gcax"]
    else:
        # Without a USA .text start (a misspelt unit name or a unit absent from the USA
        # splits) the unit cannot be checked against the ranges above, so it falls back
        # to "game". Warn so a middleware unit is not misfiled silently.
        print(
            f"Warning: {unit_name} has no .text split in config/GUPE8P/splits.txt; "
            "categorised as game",
            file=sys.stderr,
        )
    return ["game"]


for library in config.libs:
    # A library-level progress_category (the dtk-template convention) would be
    # overridden by object-level categories, so leave such a library's objects alone.
    if library.get("progress_category") is not None:
        continue

    for library_object in library["objects"]:
        # An explicit Object(..., progress_category=...) overrides the rules above.
        if library_object.options["progress_category"] is None:
            library_object.options["progress_category"] = categorize_object(
                library_object.name
            )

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
