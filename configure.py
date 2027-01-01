#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   uv run --locked python configure.py
#   uv run --locked ninja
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
from tools.versions import PS2_VERSIONS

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
    choices=VERSIONS + PS2_VERSIONS,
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
        "--no-native-compilers",
        dest="native_compilers",
        action="store_false",
        help="run every compiler through wibo (Linux)",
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
    config.native_compilers = args.native_compilers
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.9.1"
config.mwcc_tools_tag = "v0.6.0"
config.mweppc_tag = "initial2"
config.objdiff_tag = "v3.8.3-fuzzyfix.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# The MSL C, math and C++ library headers. The C++ files of src/Game search them in place of
# include/libc, and the CRI middleware before it (cflags_cri). The C files of src/Game and src/rw
# keep the C declarations in include/libc.
msl_includes = [
    "-i src/PowerPC_EABI_Support",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C/PPC_EABI/Include",
    "-i src/PowerPC_EABI_Support/MSL/MSL_C++/MSL_Common/Include",
    "-i src/PowerPC_EABI_Support/Runtime/Inc",
]

# Progress categories (decomp.dev). Every configured unit belongs to exactly one
# top-level category (game, renderware, cri, sdk, runtime). Game units may also carry a
# subtag (csd, stlib, gcax) that overlaps "game". Categories cover only the configured
# source units; original code without a configured unit belongs to no category, so the
# labels say so. categorize_objects below assigns these categories; the libraries carry
# no progress_category of their own. The PS2 builds use the same rules, so that a file
# has the same category on both consoles.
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
# Sonic Team middleware, from TickCounter (TickCounter.cpp) up to the gcax
# library: Sonicteam::System::Heap and Peripheral, SonicUSA::System::Random, the stMtn*
# motion API and, for most of the range, the Effect::System and Effect::RW3 effect
# library (EffectManager, EffectParticle, EffectRay, EffectLocus, the EffCmd*Exec
# commands and their RW3 renderers):
STLIB_ADDRESS_RANGE = (0x8040ABC8, 0x8043AA7C)
# Sega's GameCube AX sound library (gcaxSndMemory.c and the units after it):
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

# Files of the game (core game code) that have no code in the USA splits, so that no
# address places them: data that several files share or that no function defines, and
# code that only Japan and PAL have.
GAME_UNITS_WITHOUT_USA_TEXT = {
    "Game/Boss/Diablon/DiablonParam.cpp",
    "Game/Peripheral/PadStatusChecker.cpp",
    "Game/Stage/Status/GaugeMax.cpp",
    "Game/Boss/HeavyDog/HeavyDogMaxLaunchers.cpp",
    "Game/Math/Pi.cpp",
    "Game/System/FileList.cpp",
}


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
        if STLIB_ADDRESS_RANGE[0] <= address < STLIB_ADDRESS_RANGE[1]:
            return ["game", "stlib"]
        if GCAX_ADDRESS_RANGE[0] <= address < GCAX_ADDRESS_RANGE[1]:
            return ["game", "gcax"]
    elif unit_name not in GAME_UNITS_WITHOUT_USA_TEXT:
        # Without a USA .text start (a misspelt unit name or a unit absent from the USA
        # splits) the unit cannot be checked against the ranges above, so it falls back
        # to "game". Warn so a middleware unit is not misfiled silently.
        print(
            f"Warning: {unit_name} has no .text split in config/GUPE8P/splits.txt; "
            "categorised as game",
            file=sys.stderr,
        )
    return ["game"]


def categorize_objects(config: ProjectConfig) -> None:
    """Give every configured object the progress categories of its unit name."""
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


# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
if config.version in PS2_VERSIONS:
    from tools.ps2.project import configure_ps2

    if args.debug or args.non_matching:
        parser.error("PS2 builds currently support matching release builds only")
    configure_ps2(config, args.mode, args.warn, msl_includes, categorize_objects)
    sys.exit(0)

version_num = VERSIONS.index(config.version)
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

# Game flags: the base flags plus the C library headers in include/libc.
cflags_game = [
    *cflags_base,
    "-i include/libc",
]

# CRI middleware: C with its constants and strings in .rodata. Short functions are expanded without
# the keyword. Inlining is deferred: the compiler writes the functions of a file from the last to
# the first, and the variables of .bss the same way. The PS2 release has the functions of these
# files in the order of the sources, which shows the setting. MSL's headers come before those of
# include/libc: four files have the static constants of the sqrtf in MSL's <math.h>.
cflags_cri = [
    *cflags_base,
    *msl_includes,
    "-i include/libc",
    "-sdata 0",
    "-sdata2 0",
    "-str readonly",
    "-use_lmw_stmw on",
    "-inline auto,deferred",
    # Matching workaround: some functions of the library go on with values that they never set.
    # Builds without SHADOW_MATCHING give them defined values. Revisit if a common form reproduces
    # the bytes.
    *([] if config.non_matching else ["-DSHADOW_MATCHING"]),
]

# Game C++: the original carries MWCC RTTI type infos for its classes and is optimized for size
# (saving register pairs with stmw/lmw). Small functions are inlined whether or not they are marked
# inline, but only those whose bodies call no other function that could be inlined (level=1): a
# constructor that just stores three floats is inlined into a static initializer, while
# boost::checked_delete stays a call, and leaves a weak copy in the unit that uses it, if the
# destructor it calls could be inlined there (one that is virtual or defined in another file could
# not). When a whole statement is one call of an inline function, the calls in its arguments stay
# calls. A function that calls itself is expanded into itself once, unless it calls another function
# that could be inlined before that. Inlining is deferred: functions are emitted in reverse
# definition order, and the RTTI names are pooled before the function literals.
cflags_game_cpp = [
    *cflags_base,
    *msl_includes,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-RTTI on",
    "-inline auto,level=1,deferred",
]

# The code between the CRI middleware and the effect system in the link order (USA
# 0x8040ABC8-0x8042166C) looks like a library: math classes, input devices and motion code. Its
# files have C++ exception tables, which the game's own files lack.
cflags_library = [
    *cflags_game_cpp,
    "-Cpp_exceptions on",
]

# Matching workaround: keep the original unchecked accesses and unset fields in matching
# builds. The three displays, fog loader, fog task, mission target, project cache and the Egg
# Mecha canopy, Eggman, iron ball, shock wave and save-cycle check, load, save and memory-card
# units, the boss control units, DiablonPartsBarrier, the gadget model info, the box range, Tails'
# motion, CharaColliManager, CharInfo, Enemy, EnemyAttack, EnemyBaseAI, EnemyStatusCommon,
# EnemyWalkerAI, EnemyWeapon, IsndADX, TVehicleCar, TVehicleCarMove, StageSequencePlayStory,
# StageRouteDisplay, TGiCommandWindow, PlayerEffect, EggShadowAndroid and the units that include
# BulletHit.h use defined alternatives in portable builds. Revisit if a common form reproduces the
# original behaviour and bytes.
cflags_guarded = (
    cflags_game_cpp if config.non_matching else [*cflags_game_cpp, "-DSHADOW_MATCHING"]
)

# Matching workaround: the cflags_library counterpart of cflags_guarded. The matrix functions index
# each row on its own in portable builds. The control of motions saves all ratios before it
# overrides any of them, and gives its blended values a start value. The reversal of 32-bit values
# and the half-float conversion copy bytes. Random::NextInt clamps its result below count in
# portable builds.
cflags_library_guarded = (
    cflags_library if config.non_matching else [*cflags_library, "-DSHADOW_MATCHING"]
)

# Matching workaround: the cflags_game counterpart of cflags_guarded. RenderWare units keep the
# original's unset values and an unchecked result in matching builds and use defined values in
# portable builds.
# The user data plugin clears absent pointers in portable builds.
# The material list reader checks stream lengths, allocations and earlier material indices.
# The NBT builder sets the texture component size for the default float format.
# The GameCube effect writer clears the padding byte at the end of its configuration header.
# The delta morph pipeline packs only morphed streams into the portable vertex buffer.
# The line reader uses memmove for overlapping ranges in portable builds.
# The packer of single pixels stores 0 for the raster formats that it does not support.
# Revisit if a common form reproduces the original bytes.
cflags_game_guarded = (
    cflags_game if config.non_matching else [*cflags_game, "-DSHADOW_MATCHING"]
)

# The effect library (Effect::System and Effect::RW3, USA 0x8042166C-0x8043AA7C) follows the files
# of cflags_library in the link order, and its files have C++ exception tables and automatic
# inlining too. Their variables and constants are outside the small data sections. With -sym on,
# the functions of each header get a .text section of their own. That puts, for example, the header
# functions of EffectManager, EffectObject and EffectLocus after all the functions of the file
# itself, as in the original.
cflags_effect = [
    *cflags_library,
    "-sdata 0",
    "-sdata2 0",
    "-sym on",
]

# Keep the original copy of the default shape's velocity, the two floats that BlurParam leaves
# unset, the unset vertex storage in the blur, trails and rays, the early-exit unset owned pointers
# in the screen effects, the wave-shimmer offset request, and the lens-flare item reset in matching
# builds.
cflags_effect_guarded = (
    cflags_effect if config.non_matching else [*cflags_effect, "-DSHADOW_MATCHING"]
)

# Sega's GameCube AX sound library: optimized for size with stmw/lmw, read-only strings, deferred
# inlining (functions in reverse definition order) and automatic inlining one level deep: a short
# function is expanded in its callers in the same file unless it calls another short or inline
# function itself, even if that call is not expanded. fn_8043C10C is expanded in fn_8043C89C this
# way and has its own copy too.
cflags_game_gcax = [
    *cflags_game,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-inline auto,level=1,deferred",
]

# Chao::CSD UI library (game C++ without RTTI): small data off (globals in .bss, constants in
# .rodata), read-only strings (literals in .rodata), size-optimized with stmw/lmw and inlined like
# the game's own C++ (see cflags_game_cpp).
cflags_csd = [
    *cflags_base,
    *msl_includes,
    "-O4,s",
    "-use_lmw_stmw on",
    "-str reuse,readonly",
    "-inline auto,level=1,deferred",
    "-sdata 0",
    "-sdata2 0",
    "-DMSL_LESS_WITHOUT_CAST",  # see std::less in <functional>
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
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/__exception.s"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/targimpl.c"),
            Object(Matching, "PowerPC_EABI_Support/MetroTRK/targsupp.s"),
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
            # Matching workaround: as ddh/main.c above.
            Object(
                Matching,
                "PowerPC_EABI_Support/MetroTRK/gdev/main.c",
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
            Object(Matching, "Runtime.PPCEABI.H/GCN_Mem_Alloc.c"),
            Object(Matching, "Runtime.PPCEABI.H/alloc.c"),
            Object(Matching, "Runtime.PPCEABI.H/abort_exit.c"),
            Object(Matching, "Runtime.PPCEABI.H/global_destructor_chain.c"),
            Object(
                Matching,
                "Runtime.PPCEABI.H/fn_803A0208.cpp",
                # Matching workaround: disable string pooling for the allocation operators.
                # Pooling keeps both unused what() strings with the throw type descriptor,
                # growing linked .rodata by 16 bytes in all regions. Revisit if the runtime
                # headers or library flags let the linker drop both strings with pooling on.
                cflags=[*cflags_eabi, "-str reuse,nopool,readonly"],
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
        "objects": [
            Object(Matching, "rw/plugin/skin2/gcn/skingcn.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/skinstream.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/instance/instanceskin.c", cflags=cflags_game),
            Object(Matching, "rw/world/bameshop.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/geomcond.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/geominst.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/instancegeom.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/instanceworld.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/itools.c", cflags=cflags_game),
            Object(Matching, "rw/tool/2d/font.c", cflags=cflags_game),
            Object(Matching, "Game/Camera/CameraAdjust.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraAdjustParam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraFactory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraMode.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeParam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraRequest.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraShake.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraViewWindow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Motion/KeyFrameCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Motion/KeyFrameFile.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Motion/KeyFrameLight.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Motion/KeyFrameMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Motion/MotionUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Path/PathCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Path/PathData.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Debug/DefaultDebugListener.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/Player/PlayerActingInput.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorAirAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorChaosBlast.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorChaosControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorDamage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorDarkSpin.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Player/PlayerBehaviorElectricCircuit.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/Player.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Path/UnkObject_8001C5C8.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Path/JointPathList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Path/PathManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CollisionManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/SweepSphereTriangle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/TestSphereTriangle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CSD/csdTexList.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdFileSystemRW.cpp", cflags=cflags_csd),
            # Keep the original unset blend factors only in matching builds.
            Object(
                Matching,
                "Game/CSD/csdPlatformRW.cpp",
                cflags=cflags_csd if config.non_matching else [*cflags_csd, "-DSHADOW_MATCHING"],
            ),
            Object(Matching, "Game/CSD/csdTexListRW.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdInitRW.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdTexListRW2.cpp", cflags=cflags_csd),
            # The code between csdAccess and csdMatrix (USA (GUPE8P) 0x8035C5CC-0x8035F81C) is six
            # files. Only the name of the last one, csdLoader.cpp, is known, from its allocations.
            # Two other builds show the boundaries. The E3 2005 prototype (G9SJ8P) expands calls of
            # any depth within a file, but still calls TransformPoint, SwapBytes and the setters of
            # RenderState from the neighbouring groups. The Xbox version has the same groups of
            # functions in another link order.
            Object(Matching, "Game/CSD/csdAnimation.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdByteOrder.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdDraw.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/fn_8035EB70.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdInit.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdLoader.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdMatrix.cpp", cflags=cflags_csd),
            Object(Matching, "Game/Resource/ResourceManagerTask.cpp", cflags=cflags_game_cpp),
            # Links from source in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). The string
            # copies after the file's own functions (0x80014CF4-0x800150FC) are its instances of
            # <string>. The linker discards the weak Resource destructor and vtable that the
            # file also emits (the original's copies precede it).
            Object(Matching, "Game/Resource/ResourceOneFile.cpp", cflags=cflags_game_cpp),

            Object(Matching, "Game/Camera/Camera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CollisionResult.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CollisionDetail.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CollisionResultList.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Effect/EffectArrangerUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectManagerUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectVolumeShadowUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangeBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangeBox.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Collision/RangeCapsule.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangeCylinder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangePlane.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangeSphere.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/RangeTriangle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/MovieManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/UnkLock_800379E4.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/RpAtomicMCC.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/ClumpUtility.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/TextureManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/DrawUtility.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/UpdateClumpUVAnim.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/BitTable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/BlockManage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Calc.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Csd.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/CsdSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/DestroyManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Endian.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/ExpandBG.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Fade.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/FileManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/ThreadBank.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/BGReadManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Thread.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/HandleUser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/HandleListPool.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/HandleTable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/HeapSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/LandManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Light.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/LightMotionPlayer.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/main.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectObjectUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectParticleUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectRayUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectSystemUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CSD/csdmMotionPalette.cpp", cflags=cflags_csd),
            # Matching builds keep the original's reads of unset members (see the @bug notes in the
            # file).
            Object(
                Matching,
                "Game/CSD/csdmMotionPattern.cpp",
                cflags=cflags_csd if config.non_matching else [*cflags_csd, "-DSHADOW_MATCHING"],
            ),
            Object(Matching, "Game/CSD/csdMotionPalette.cpp", cflags=cflags_csd),
            # The accessors of an element's packed word. They follow csdMotionPalette's functions in
            # the Xbox version, too. As one file they could not: Visual C++ emits functions in
            # source order, and this compiler's deferred inlining emits them in reverse.
            Object(Matching, "Game/CSD/csdNode.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmScene.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmNode.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmProject.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmSceneList.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmSceneMotionRepeat.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdmSceneObserver.cpp", cflags=cflags_csd),
            Object(Matching, "Game/Common/Gravity.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/BossSonic/BossSonic.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/BossSonic/BossSonicControlAI.cpp", cflags=cflags_guarded),
            Object(
                Matching,
                "Game/Player/BossSonic/BossSonicControlFactory.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(Matching, "Game/Player/BossSonic/BossSonicTarget.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Player/Npc/NpcSonicTypeBehaviorFactory.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Player/Npc/NpcFlyTypeControlFactory.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Player/Npc/NpcFlyTypeBehaviorFactory.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Player/Npc/NpcSonicTypeControlFactory.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/PlayerPostManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Des.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/MD5.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle/TMemoryCardCtrl.cpp", cflags=cflags_game_cpp),
            # Inferred boundary. The three save-data helpers use no task statics. In all regions
            # the key starts an eight-byte aligned .sdata2 block after the five padding bytes
            # following the task's "%s" string.
            Object(Matching, "Game/SaveCycle/MemoryCardUtil.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle/TMemoryCardDrive.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/SaveCycle/TMemoryCardHeader.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8029C1F4-0x8029DBAC
            # (86 functions: the gadget hooks, the gadget task, the enemy, its belt task, the static
            # initialiser and 34 adjustment thunks) with its .ctors, .rodata, .data, .sdata, .sbss
            # and .sdata2.
            Object(Matching, "Game/Enemy/EggShadowAndroid.cpp", cflags=cflags_guarded),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8029DBAC-0x8029F4D0 (43
            # functions) with its .rodata, .data, .bss, .sdata, .sbss and .sdata2.
            Object(Matching, "Game/Enemy/AI/EggShadowAndroidAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/EggMeca/EggMeca.cpp", cflags=cflags_guarded),
            # In portable builds GET_ATK initializes the timer read by its first Update.
            Object(Matching, "Game/Boss/EggMeca/EggMecaModeCtrlUnit.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/Math.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/MatrixUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Memory.cpp", cflags=cflags_game_cpp),
            # Portable builds keep the message text offsets and convert the file and font
            # byte orders independently of the host.
            Object(Matching, "Game/System/MessageDisp.cpp", cflags=cflags_guarded),
            # Portable builds keep archive offsets until use, initialize the request's last
            # word and the stream, and clear the buffer pointer after a failed read.
            Object(Matching, "Game/System/OneFile.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/System/OneFileAsyncManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Perfomance.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Render.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/RofsVolume.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/SharedListPool.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/Task.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/TextureChange.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/TextureChangeManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetMultiTrigerManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetParticleCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionModelMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionScene.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Event/PjsEventCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventObjectList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventPlayerList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventScript.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/EventControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/EventFolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetPickup.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetStageData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetSwitchManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetUserData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageInfoTable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageInitalizeTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/KeyboardManager.cpp", cflags=cflags_library),
            Object(Matching, "Game/Peripheral/MouseManager.cpp", cflags=cflags_library),
            Object(Matching, "rw/plugin/collis/ctdata.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/collis/colldata.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/collis/collquery.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/dmorph/dmphanim.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/dmorph/dmphgeom.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/dmorph/dmphintp.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/dmorph/rpdmorph.c", cflags=cflags_game),
            Object(Matching, "rw/fn_804448B8.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/plugin/hanim/stdkey.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/plugin/hanim/rphanim.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/rpptank.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcncallbacks.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcnrender.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcntransforms.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_nc_ppm.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_cc_ppm.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_nc_cs_nr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_cc_cs_nr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_nc_pps_nr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_cc_pps_nr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_nc_cs_ppr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_cc_cs_ppr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_nc_pps_ppr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/ptank/gcn/ptankgcn_cc_pps_ppr.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/bsplit.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/rpskin.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/skinmatrixblend.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/skingcnasm.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/skinmatfxgcn.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/skin2/gcn/skingcnm.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/userdata/rpusrdat.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/plugin/uvanim/stdkey.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/uvanim/linear.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/uvanim/param.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/uvanim/rpuvanim.c", cflags=cflags_game),
            Object(Matching, "rw/world/babinwor.c", cflags=cflags_game),
            Object(Matching, "rw/world/baclump.c", cflags=cflags_game),
            Object(Matching, "rw/world/bageomet.c", cflags=cflags_game),
            Object(Matching, "rw/world/balight.c", cflags=cflags_game),
            Object(Matching, "rw/world/bamateri.c", cflags=cflags_game),
            Object(Matching, "rw/world/bamatlst.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/world/bamesh.c", cflags=cflags_game),
            Object(Matching, "rw/world/basector.c", cflags=cflags_game),
            Object(Matching, "rw/world/baworld.c", cflags=cflags_game),
            Object(Matching, "rw/world/baworobj.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/bapipew.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/gcpipe.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/vtxfmt.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/wrldpipe.c", cflags=cflags_game),
            Object(
                Matching, "rw/world/pipe/p2/gcn/nodeGameCubeAtomicAllInOne.c", cflags=cflags_game
            ),
            Object(
                Matching,
                "rw/world/pipe/p2/gcn/nodeGameCubeWorldSectorAllInOne.c",
                cflags=cflags_game,
            ),
            Object(Matching, "rw/world/pipe/p2/gcn/gclights.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/gcmorph.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/native.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/setup.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/ibuffer.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/vbuffer.c", cflags=cflags_game),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/vtools.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/world/pipe/p2/gcn/instance/vtxdesc.c", cflags=cflags_game),
            Object(Matching, "rw/tool/2d/brush.c", cflags=cflags_game),
            Object(Matching, "rw/tool/2d/gstate.c", cflags=cflags_game),
            # Matching workaround: level 7 limits recursion in Rt2dPathUnlock. The lowest
            # inline_max_size that also matches Rt2dPathMoveto without regressions is 481.
            # Values 481 through 487 work. At 480 Rt2dPathDestroy and rt2dPathDestruct lose a
            # level, and at 488 Rt2dPathMoveto gains one. The original settings are unknown.
            # Revisit if the recursive source forms or library flags are recovered.
            Object(
                Matching,
                "rw/tool/2d/path.c",
                cflags=[*cflags_game, "-inline auto,level=7", "-pragma \"inline_max_size(481)\""],
            ),
            Object(Matching, "rw/tool/2d/stroke.c", cflags=cflags_game),
            Object(Matching, "rw/tool/2d/object.c", cflags=cflags_game),
            Object(Matching, "rw/tool/2d/tri.c", cflags=cflags_game),
            Object(Matching, "rw/tool/anim/rtanim.c", cflags=cflags_game),
            Object(Matching, "rw/tool/charse/chrprint.c", cflags=cflags_game),
            Object(Matching, "rw/tool/charse/rtcharse.c", cflags=cflags_game),
            Object(Matching, "rw/tool/dict/rtdict.c", cflags=cflags_game),
            Object(Matching, "rw/tool/fsyst/rtfsyst.c", cflags=cflags_game),
            Object(Matching, "rw/tool/fsyst/rtfsmgr.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/fn_8047A7C8.c", cflags=cflags_game),
            Object(Matching, "rw/tool/intsec/rtintsec.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/babinary.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/bacolor.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/baerr.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/balist.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/bamatrix.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/bamemory.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/baresour.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/bastream.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/batkbin.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/batkreg.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/bavector.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/resmem.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/rwgrp.c", cflags=cflags_game),
            Object(Matching, "rw/src/plcore/rwstring.c", cflags=cflags_game),
            Object(Matching, "rw/os/gcn/osintf.c", cflags=cflags_game),
            Object(Matching, "rw/src/babbox.c", cflags=cflags_game),
            Object(Matching, "rw/src/babincam.c", cflags=cflags_game),
            Object(Matching, "rw/src/babinfrm.c", cflags=cflags_game),
            Object(Matching, "rw/src/babintex.c", cflags=cflags_game),
            Object(Matching, "rw/src/bacamera.c", cflags=cflags_game),
            Object(Matching, "rw/src/badevice.c", cflags=cflags_game),
            Object(Matching, "rw/src/baframe.c", cflags=cflags_game),
            Object(Matching, "rw/src/baimage.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/src/baimras.c", cflags=cflags_game),
            Object(Matching, "rw/src/baraster.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/src/baresamp.c", cflags=cflags_game),
            Object(Matching, "rw/src/basync.c", cflags=cflags_game),
            Object(Matching, "rw/src/batextur.c", cflags=cflags_game),
            Object(Matching, "rw/src/batypehf.c", cflags=cflags_game),
            Object(Matching, "rw/driver/common/palquant.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dl2drend.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dlconvrt.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/driver/gcn/dldevice.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dlraster.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dlrendst.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dlsprite.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dltexdic.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dltextur.c", cflags=cflags_game),
            Object(Matching, "rw/driver/gcn/dltoken.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/baim3d.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/bapipe.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2altmdl.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2core.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2define.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2dep.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2heap.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2renderstate.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/p2resort.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/gcn/im3dpipe.c", cflags=cflags_game),
            Object(Matching, "rw/src/pipe/p2/gcn/nodeDolphinSubmitNoLight.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/matfx/rpmatfx.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/matfx/gcn/effectPipesGcn.c", cflags=cflags_game_guarded),
            Object(
                Matching,
                "rw/plugin/matfx/gcn/multiTexGcnData.c",
                cflags=cflags_game_guarded,
            ),
            Object(Matching, "rw/plugin/matfx/gcn/multiTexGcnPipe.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/matfx/gcn/multiTexGcn.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/matfx/gcn/nbtGen.c", cflags=cflags_game_guarded),
            Object(Matching, "rw/plugin/matfx/multiTex.c", cflags=cflags_game),
            Object(Matching, "rw/plugin/matfx/multiTexEffect.c", cflags=cflags_game),
            Object(Matching, "Game/Motion/MotionSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Motion/MotionBinding.cpp", cflags=cflags_game_cpp),
            # The loader and the task each have a 1.0f literal. The loader's pointer and
            # the task's creation guard also start at separate eight-byte boundaries.
            Object(Matching, "Game/Stage/FogData.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Stage/FogSet.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/GadgetModelInfo.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Gadget/Common/ArtWorkBreakableOrnament.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Gadget/Common/ArtWorkOrnament.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/BreakObj.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Cage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/CaptureCage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyDataFile.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyDispCommon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyMoveCommon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyParamCommon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyPath.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyRange.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyShield.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyStatusCommon.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/EnemyWalker.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyWeapon.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Common/StoryCheck.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/EnemySetTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/Vehicle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleCar.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Vehicle/VehicleCarDriver.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleCarMove.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Vehicle/VehicleCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFixEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFixEye2.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFree.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFixLook.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFixLook2.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeFixLookChar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeGeneral.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeLookFront.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeSetCamEdit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeSetEditor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeTestPlayer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeTestPlayerNoRot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectManagerPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraRender.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/PlayTime.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/RenderStatic.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Weapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponAntiAircraftRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponAntiTankMissile.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponAutoRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/SaveData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/SystemModeManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBazooka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBigBarrel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponEggBazooka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBlackBarrel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponFlashShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBlackSword.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponCannonBase.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/WeaponData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponGrenade.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSubMachineGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponGunBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponHandGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponItem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponEggGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponTankCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponLightShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponLockonBase.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/WeaponLockonMark.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponVulcan.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Resource/ResourceOneFileReq.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/Npc/NpcSonicMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcControlNoControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcControlRestartFollow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcControlSonicType.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcHand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcSonicTypeExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcManage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcWatch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcSpawn.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/Npc.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponRingShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponRocketLauncher.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectObjectPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectParticle3DPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraObstacle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/SetCameraData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/SetCameraDataManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/SetCameraRange.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/SetCameraTrigger.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/ExternalCameraRequest.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageBaseCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageCameraManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageUtilityCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraMode.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageCameraSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageDefaultCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/StageCameraPostProcess.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/Advertise.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/AdjustLinerWorld.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/AdjustLinerLocal.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/AdjustOnlyAov.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/AdjustCosRot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraFactory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/PlayerJingle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/ActStageController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/AudioLoopManagerTask.cpp", cflags=cflags_game_cpp),
            # Inferred file boundaries. The three groups of methods have separate names
            # and RTTI records. The first name ends four bytes before the next aligned string,
            # and both the task vtable and RTTI record end four bytes before CharCommandUnit's.
            Object(Matching, "Game/Common/CharCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CharCommandManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CharCommandUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CharCommonCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CharInfo.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Common/TaskManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/TextureUVAnimManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/throw_exception.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcFlyTypeExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcDoomsEyeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/LightColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CharInfoTable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBehaviorFly.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBehaviorHide.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorDead.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorDriveVehicle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorEdgeHang.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Player/PlayerBehaviorExternalControl.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/PlayerBehaviorFall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorGrind.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorGround.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorGroundAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorHomingAttack.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorHomingJump.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorOttotto.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorPickupObject.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorPickupWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorSliding.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorSomethingHang.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorJump.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorJumpDash.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorLanding.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorLaunch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorLightDash.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorLineHang.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorSpinDash.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorStream.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorThrow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorTurnOver.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorWallHang.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerBehaviorWallJump.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerCalc.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerCharaColliMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBehaviorIdle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CommonBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/AudioManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/CullingGroup.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/UnkObject_801DDE9C.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/DeltaMorphAnimManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/PickupCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/GameDefaultParam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/IsndADX.cpp", cflags=cflags_guarded),
            # IsndAudioTableUnit.cpp, IsndCallSE.cpp and SoundEffectRange.cpp are separate files,
            # as their .sdata2 pools show (USA addresses): "" at 0x805F5E00 is followed by 7 zero
            # bytes before the 4-byte constant at 0x805F5E08 (one file would place it at
            # 0x805F5E04), 60.0f at 0x805F5E48 by a zero word, and the pool from 0x805F5E50 repeats
            # 0.0f and 100.0f from the pool before it.
            Object(Matching, "Game/Sound/IsndAudioTableUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/IsndCallSE.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/SoundEffectRange.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/GameSystem.cpp", cflags=cflags_game_cpp),
            # The constructor of UnkObject_801E29CC and its Singleton pointer; the original file
            # name is unknown.
            Object(Matching, "Game/Common/UnkObject_801E29CC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/LineTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/PauseManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/Target.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/TargetManageTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/CommandCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/OwnerSet.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/FootingRoll.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/FootingBreak.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecBarrier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCoreWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecSearchLight.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecSecurityCode.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Gadget/Cyber/ElecSecurityCodeGenerator.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Gadget/Cyber/ElecBlock.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecSpringPanel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Gadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCallback.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCharCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCommonData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetCrash3D.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetDebug.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/SecurityLaser.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Castle/BreakWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/Catapult.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/DamageBlock.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Door.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/EggBalloon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Footing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Elevator.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/FootingMovable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/StretchGrass.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/Vine.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecBar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/SuperComputer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/HideDistantNpc.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCoreProgram.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponBattery.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecFireWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCristalWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecKyuu.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/MagmaGuard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/PopFooting.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/JumpBoard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/LongSpring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/PoisonGas.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/GunSoldierVoice.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/EggLastMech/EggLastMech.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/EggLastMech/EggLastMechGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/EggLastMech/EggLastMechTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BAGunShip.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BAMine.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BAShield.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Balloon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/BatteryArmy.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Common/BatteryBlackKiller.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Vehicle/Walker.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/ThrowBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/WaitInitialize.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/EnemyMissionQuery.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcKnucklesMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/WalkerModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcKnuckles.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcSonic.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEggMonitor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcDoomsEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcMaria.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcMariaMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcTails.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcTailsMotion.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/Npc/NpcTailsTail.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcOmega.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcOmegaMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEspio.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEspioMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcVector.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcVectorMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcRouge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcRougeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBee.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBeeMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBeeFeather.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Boss/EggLastMech/EggLastMechPathNavigator.cpp",
                cflags=cflags_guarded,
            ),
            Object(
                Matching, "Game/Boss/EggLastMech/EggLastMechSlotDisp2D.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Boss/EggLastMech/EggLastMechSlotSwitch.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/Npc/NpcAmy.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcAmyMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirSaucer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirWing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirWingCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirWingModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/BirdPathFollower.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliMoveRecord.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleCharaColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirSaucerPathFollower.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/EggLastMech/EggLastMechArenaGrid.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Vehicle/VehicleCharaColliMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/KeyCount.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossVarParam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/MaterialBlink.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Boss/EggLastMech/EggLastMechEffectController.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(Matching, "Game/GameState/GameClock.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossDesireManager.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Player/BossSonic/BossSonicSubControlJump.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(
                Matching, "Game/Player/BossSonic/BossSonicDesireBase.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching,
                "Game/Player/BossSonic/BossSonicDesireCounterAttack.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(
                Matching, "Game/Player/BossSonic/BossSonicDesireDodge.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Player/BossSonic/BossSonicDesireMove.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/BossSonic/BossSonicExecuter.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Player/BossSonic/BossSonicSubControlDodge.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(
                Matching, "Game/Player/BossSonic/BossSonicDesireAttack.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/BossSonic/BossSonicWork.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/VehicleArrow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/BlastBreak.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/BlockChange.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BASwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/GrindGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerKind.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectLocusUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventLight.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/CloseWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/DefenseWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCircuitColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetSeLoop.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetSeOneShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecSmallCube.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCube.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecFan.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Ark/Meteor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/Meteors.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecRollHexa.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Base/WatchCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletLaser.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/WeaponLaserRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ScatteringWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/DefenseShield.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/DefenseSystem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponReflector.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSplitter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponVacuumPod.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/ArkCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonParam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsBody.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsCharge.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/Diablon/DiablonPartsChargeMeter.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsHead.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsShoulder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonSetData.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/Diablon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsHPGauge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsModelBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcVectorSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcAmySound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBeeSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcDoomsEyeSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEggMonitorSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEspioSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcKnucklesSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcMariaSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcOmegaSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcRougeSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcSonicSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcTailsSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerSoundBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyAttack.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/Diablon/DiablonEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecFootingRotate.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/TestEffBelt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/TestEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/TestEffLocusMultiVtx.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Sample.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorEvent.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorIdle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorWipe.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireEvent.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireWipe.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsBarrier.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/EggMeca/EggMeca511.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/EggMeca/EggMeca411.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/EggMeca/EggMeca310.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerBehaviorSuper.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0000.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0402.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/CountMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/Mission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/MissionFactory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/MissionManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/RingMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/ActionButtons.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/BulletCount.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/LifeCount.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/HeroDarkGauges.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/GaugeMax.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/RingCount.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/SavePoints.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/ScoreCounters.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Status/VehicleHealth.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/TimerCountMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/TimerGoalMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/TimerMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/BirdModelBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirBoltModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/BirdBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/AirBolt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageSequenceBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageSequenceManager.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlay2POnce.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlay2PThree.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlayEvent.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlayOnce.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlayStory.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Stage/StageBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageMovie.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealMovie.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageRouteDisplay.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/CsdOneShot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvDigitFontLoader.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageStaffroll.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Stage/Sequence/StageSequencePlayFlashback.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(Matching, "Game/Stage/Sequence/StageSequencePlayFlashbackQueue.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Sequence/StageSequencePlayHard.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Common/AttackHitList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvCsdEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/PadButtonSet.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectKage.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/EggLastMech/EggLastMechFeverRing.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Peripheral/ManagerImpGc.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Sequence/StageSequenceMovieTest.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/Npc/NpcControlFlyType.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/GoalMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/EnemyMission.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/FileList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/BasicMessage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/CountMessage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/Message.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/MissionMessageTable.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Mission/TimerMessage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/CityBombBig.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/CityGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/CityBombSmall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponChaosSpear.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponDarkHammer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/Helicopter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcTalk.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/HintController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponHeavyShot.cpp", cflags=cflags_game_cpp),
            # The data match by contents once the 83 definitions the linker discards are set aside
            # (65 weak copies, such as boost::bad_weak_ptr's vtable, and 18 local ones, such as the
            # boost::bind placeholders _2 to _9); the original keeps zero-filled holes in .data where
            # three of those vtables were, and its .rodata and .sbss end with 1 and 3 bytes of
            # alignment padding. .sdata2 is writable (WA) here and allocatable only (A) in the
            # original.
            Object(Matching, "Game/Weapon/Bullet/BulletChaosSpear.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/City/FallRoad.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/City/BreakRoad.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/GunBuilding.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/DiscError.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SavePointSelect.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/ProgressiveSel.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x8017B50C-0x8017DBCC
            # (170 functions: the enemy headers' inline members for EggPawn's vtable, EggPawnBase,
            # EggPawn and EnemyTemplate<EggPawnBase, EggPawnAI> with 34 adjustment thunks) and its
            # data, the .sbss from the enemy headers' function-local statics at 0x805EF340 on.
            Object(Matching, "Game/Enemy/EggPawn.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/EggPawnAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkWingLargeAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkWingSmallAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkWormAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkSoldierAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/FlyerCommonAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/GunBeetleAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/GunBigfootAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/GunRobotAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/GunSoldierAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/SoldierCommonAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/BkLarva.cpp", cflags=cflags_game_cpp),
            # The original passes an integer to %f for the move speed labels. Portable builds
            # take the value from the float field of the parameter cursor.
            Object(Matching, "Game/Enemy/BkSoldier.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/BkWingLarge.cpp", cflags=cflags_game_cpp),
            # Matches once the definitions that the linker discards are set aside: weak function
            # copies (among them the destructors of EnemyFlyerCommon, TEnemyCommonBase,
            # EnemyRefBase, FlyerCommonAI and BkWingSmallAI, FlyerSetData's constructor and boost's
            # shared pointer and count members), the weak vtables of EnemyFlyerCommon,
            # TEnemyCommonBase, EnemyRefBase, MotionSequenceModule and
            # boost::detail::sp_counted_base with the last two's type records and names, weak
            # statics in .sbss and .bss with their destructor records, and .sdata2 literals that
            # only the discarded copies load. The original's .rodata ends with 6 bytes of alignment
            # padding and its .data and .sdata with 4; its .sdata2 is allocatable only (A) where
            # this build's is writable (WA).
            Object(Matching, "Game/Enemy/BkWingSmall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/BkWorm.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/FlyerCommonBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/GunBeetle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/GunRobot.cpp", cflags=cflags_game_cpp),
            # Links only together with BkSoldier.cpp: the linker keeps that file's copies of the
            # vtables that both compile and leaves the space of the others empty here (0x730 bytes
            # at USA (GUPE8P) 0x805390D4).
            Object(Matching, "Game/Enemy/GunSoldier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/SoldierCommonBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AttackObject.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/EnemyWalkerAI.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/Enemy.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/EnemyBaseAI.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Enemy/EnemyCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerCommand.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerControlApproach.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerControlBukuu.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerControlUserInput.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerHistory.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerInput.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerManage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerOption.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerPath.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadow.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowBehavior.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowExecuter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowMotionHand.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionContinueAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Stage/Action/StageActionDeadAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Action/StageActionEndAction.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionEventAction.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Action/StageActionFlashbackAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Stage/Action/StageActionGoalAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Action/StageActionInitAction.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionPauseAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Stage/Action/StageActionPlayAction.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionRestartAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/GameState/SequenceState.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/ScoreData.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionResult2PAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Stage/Action/StageActionSaveAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealSynopsis.cpp", cflags=cflags_guarded),
            # Only the images of Japan and PAL have a part of this file.
            Object(Matching, "Game/Peripheral/PadStatusChecker.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealStaffRoll.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/StaffRollFont.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/StaffRollMovies.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/StaffRollText.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/AdvRealLogo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CollisionEffect.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/ItemIcon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/WalkerCannonModel.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Stage/Action/StageActionShowAction.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/GamePeripheralTask.cpp", cflags=cflags_game_cpp),
            # Vibration::Manager and ManagerTask, then ManagerUnit and its request list: two units,
            # since each ends with its own run of template copies and every data section divides
            # at the same point. The file names are inferred from the classes.
            Object(Matching, "Game/Peripheral/VibrationManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/VibrationManagerUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/VibrationParams.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/VibrationRequest.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/VibrationServer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Peripheral/VibrationServerGC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Vehicle/VehicleEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowMotionSub.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/EmbeddedWeapons.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerBarrier.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBarrierHeatEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerBarrierMagnetEffect.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/Player/BossSonic/BossSonicControlRestart.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(Matching, "Game/Gadget/Common/ContainerDebris.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerItem.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ThrowVacuumBomb.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/VacuumBomb.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Stage/Action/StageActionTimeupAction.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching, "Game/Stage/Action/StageActionTryAgainAction.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Player/PlayerTargetBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/HintCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetBuilderCrashInfoCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/GadgetBuilder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/StageTitleTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowMotionEye.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerWatch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerWeaponBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GiPause.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/folderPause.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/folderStoryRoute.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/folderTargetWindow.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiNumberDisplay.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliBaseCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliBody.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliBodyCharInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/UnkObject_800C18AC.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliGeneral.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Collision/CharaColliGeneralBone.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Collision/CharaColliGeneralCharInfo.cpp", cflags=cflags_game_cpp
            ),
            # CharaColliManager with the inline copies that the file emits: USA (GUPE8P) .text
            # 0x800C3ED4-0x800C90B4.
            Object(Matching, "Game/Collision/CharaColliManager.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Collision/CharaColliManageTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/MotionSequenceModule.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetAdapter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetDataControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetFileName.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetFileFormat.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Set/SetManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/BuildSettings.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/GameState.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x800A25E0-0x800A72E4
            # (174 functions) with its .rodata, .data, .bss, .sdata, .sbss, .sdata2 and .sbss2.
            Object(Matching, "Game/Player/PlayerEffect.cpp", cflags=cflags_guarded),
            # Player::Executer, Player::WaitTalkingCommand and their template copies
            # span 0x800A72E4-0x800A82C8 in USA (GUPE8P).
            Object(Matching, "Game/Player/PlayerExecuter.cpp", cflags=cflags_game_cpp),
            # The split covers the whole original file: USA (GUPE8P) .text 0x800CBC1C-0x800D216C
            # (255 functions) with its .ctors, .rodata, .data, .bss, .sdata, .sbss and .sdata2.
            Object(Matching, "Game/Gadget/Ruins/FleetHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/PowerDeviceCage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/PowerDeviceNaked.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/RainEffect.cpp", cflags=cflags_game_cpp),
            # Four gaps in RollCircle's .data hold the slots of five weak vtables kept
            # in earlier objects. The linker leaves 84 zero bytes between the retained records.
            Object(Matching, "Game/Gadget/Ruins/RollCircle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/FireRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/Monster.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/MonsterControl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/Gong.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/ShootingGameBalloon.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Gadget/Circus/ShootingGameManagerTask.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Boss/EggLastMech/EggLastMechAIState.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/EggLastMech/EggLastMechCamera.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/EggLastMech/EggLastMechSlotManager.cpp", cflags=cflags_game_cpp
            ),
            Object(Matching, "Game/Gadget/Lab/BombingWall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Lab/BombServer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Lab/GunLift.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Lab/Researcher.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/LamborghiniCamera.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonBehaviorMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonDesireMove.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsBeam.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/Diablon/DiablonPartsBomb.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/Diablon/DiablonPartsCameraControl.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Stage/Stg0202.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/BKTank.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/BKTankColi.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/BKTankController.cpp", cflags=cflags_game_cpp),
            # Portable builds cap the random indices and initialize each object's alpha.
            Object(
                Matching,
                "Game/Boss/DevilDoom/DevilDoomCtrlUnit_PsychoObject.cpp",
                cflags=cflags_guarded,
            ),
            Object(
                Matching, "Game/Boss/DevilDoom/DevilDoomCtrlUnit_Bit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Stage/Stg0301.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0504.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0503.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0601.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0602.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionEffect.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventActionFade.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventCenter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/PjsEventUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossDesireBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/StonePole.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/StoneStatue.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/Tornado.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ruins/TornadoCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/CityChaosEmerald.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Container.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerBehavior.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Bomb.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Gadget/Common/MissionClearCollision.cpp", cflags=cflags_game_cpp
            ),
            Object(
                Matching,
                "Game/Gadget/Common/DebugMissionClearCollision.cpp",
                cflags=cflags_game_cpp,
            ),
            Object(Matching, "Game/Gadget/Base/RailSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/DarkSpinEntrance.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/SuctionPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectLauncherPJS.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/OptionFlags.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/SoundModeOption.cpp", cflags=cflags_game_cpp),
            # USA and Japan contain only the 50 Hz getter. PAL adds the selection screen.
            Object(Matching, "Game/Advertise/PalSel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcSound.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealMemoryCheck.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/SecretDisk.cpp", cflags=cflags_game_cpp),
            Object(
                Matching, "Game/Boss/BlackBull/BlackBull0210CtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Boss/BlackBull/BlackBull0210.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/BlackBull/BlackBull0210ModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Gadget/Circus/GiantLantern.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/VacuumObject.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Common/VacuumRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponVacuumBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BlackBull/BlackBull.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/BlackBull/BlackBull0412.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/BlackBull/BlackBull0412ModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Gadget/Ark/GravityChangeSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecAccessPanel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDog.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/HeavyDog/HeavyDog0510ModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDog0510.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDogMaxLaunchers.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDog0410.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/HeavyDog/HeavyDog0410ModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Boss/DevilDoom/DevilDoomCtrlUnit.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/DevilDoom/DevilDoom.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/DevilDoom/DevilDoomModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Gadget/Common/VacuumContainer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/BaseDoor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerHard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerUnbreak.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/DashPanel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/DashRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/EnergyCore.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Fan.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Fire.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Fruit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/GoalRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/HealingUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/HintRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ItemBox.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Ring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Rocket.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SavePoint.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetCharacter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ScatteringRing.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SecretDoor.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SecretKey.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetParticle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetVehicle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Spring.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Switch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/TargetSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/UpDownReel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Stick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/TurnOver.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/WarpHole.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/ShootingGameScore.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/ThreatObjHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/Weight.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/CatchStick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletModel.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletRing.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/Bullet/BulletUtility.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/Bullet/BulletBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletCannonBomb.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/Bullet/BulletGun.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/Bullet/BulletHoming.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerCharaColli.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiHPGaugeBoss.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GiHdGage.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiHissatu.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiHPGaugeEnemy.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GameInfomation.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/WeakListPool.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/MemoryFunctions.cpp", cflags=cflags_game_cpp),
            Object(
                Matching,
                "Game/System/gcn.c",
                cflags=[
                    *cflags_game,
                    "-O4,s",
                    "-use_lmw_stmw on",
                    "-str reuse,readonly",
                    "-inline auto,deferred",
                ],
            ),
            Object(Matching, "Game/System/RsFramework.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/HeapAlignment.c", cflags=cflags_game),
            Object(Matching, "Game/Weapon/Bullet/Bullet.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/Bullet/BulletCannon.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Effect/EffectCommandExec.cpp", cflags=cflags_effect_guarded),
            # Matching workaround: extab_padding writes the original's two padding bytes of the
            # exception action record of shared_count's constructor (extab+0x16E, 02 55 in all three
            # regions). MWCC fills that padding with leftover stack contents, so no compiler host
            # reproduces it; the code and the meaningful exception data match. No code reads these
            # bytes, so nothing is left to revisit.
            Object(
                Matching,
                "Game/Effect/EffectManager.cpp",
                cflags=cflags_effect,
                extab_padding=b"\x02\x55",
            ),
            Object(Matching, "Game/Effect/EffectSystem.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectGlobalParam.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectLensFlare.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectShimmer.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectLocus.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectRayRW3.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectGlareRW3.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectBlurRW3.cpp", cflags=cflags_effect_guarded),
            Object(
                Matching, "Game/Effect/EffectGlobalLensFlareRW3.cpp", cflags=cflags_effect_guarded
            ),
            Object(Matching, "Game/Effect/EffectManagerRW3.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectObjectRW3.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectParticleRW3.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectArrangerRW3.cpp", cflags=cflags_effect),
            Object(
                Matching, "Game/Effect/EffectFullScreenShimmerRW3.cpp", cflags=cflags_effect_guarded
            ),
            Object(Matching, "Game/Effect/EffectVolumeShadowRW3.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectScreenColorRW3.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectGlobalParamRW3.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectLocusRW3.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Camera/CameraModeMtnViewer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeStop.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraModeUser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponStick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponStickBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/CityLaserHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/City/FallBuildingHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/CandleStick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/ChaoHolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/CircusBall.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/CircusPole.cpp", cflags=cflags_game_cpp),
            # Two gaps in Coaster's .data cover four weak vtables kept in earlier files.
            # The linker leaves 72 zero bytes in their place.
            Object(Matching, "Game/Gadget/Circus/Coaster.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Circus/Cream.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCircuit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCircuitEntrance.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCristalWallSwitch.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Effect/EffectGlobalParamUSA.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/MessageTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcBehaviorFirstMeet.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/Npc/NpcEggMonitorMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GiCommandWindow.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiRingChallenge.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GiScoreDisplay.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/ResultTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/CurrentStage.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameState/FrameTime.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/NpcNameDisplay.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecSmallPillar.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecWakka.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/GravityChangeCollision.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/GravityChangeZone.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/GravitySignBoard.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecPanel.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Cyber/ElecPanelManagerTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/InitManager.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Event/EventMovieManager.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Stage/StageTriggerEventTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/EscapePlaneColi.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/EscapePlaneController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/SpaceGadget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Ark/BackDrop.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDog0510CtrlUnit.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/BlackBull/BlackBull0412CtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Gadget/Ark/ArkLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecUtility.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialShadowRifle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialVacuumEgg.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponWormShooter.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialHealCannon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecial.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialKatana.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialOmochaoGun.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponSpecialSatelliteLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/WeaponAirBolt.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyRender.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ContainerSecret.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraManagerUnit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraScreenManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraScreen.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0502.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/EggBalloonColi.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Castle/EggBalloonController.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerResourceManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletSatelliteLaser.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletVacuum.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/ThrowContainer.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/Magma.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Common/SetGenerator.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/ThrowObject.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameState/SplitScreen.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossRootTask.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowSuper.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Boss/BlackDoom/BlackDoomCtrlUnit.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/AdvSelectStageTable.cpp", cflags=cflags_guarded),
            Object(
                Matching,
                "Game/Boss/BlackDoom/BlackDoomCtrlUnit_AlterEgo.cpp",
                cflags=cflags_guarded,
            ),
            Object(Matching, "Game/Boss/BlackDoom/BlackDoom.cpp", cflags=cflags_guarded),
            Object(
                Matching, "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.cpp", cflags=cflags_guarded
            ),
            Object(Matching, "Game/Stage/Stg0710.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0403.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0200.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/GunBigfoot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/BkGiant.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EggPierrot.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyVacuumBullet.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/EnemyVacuumObject.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowWeapon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowWeaponCannon.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerShadowWeaponGun.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerShadowWeaponLockon.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowWeaponStick.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Player/PlayerShadowWeaponVacuum.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Weapon/WeaponTorch.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Player/PlayerShadowElectric.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkGiantAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/EggPierrotAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/CameraTargetInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossMotion.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossRender.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossTarget.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossAfterCtrl.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Sound/AudioGCN.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/StageStatus.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossCharaColli.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Camera/PJSCameraTargetInfo.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossCtrlUnit.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Gadget/Common/Parachute.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Stage/Stg0501.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/EscapePlane.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Base/EscapePlaneRail.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/BkNinja.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkNinjaAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/BkChaos.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Enemy/AI/BkChaosAI.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Weapon/Bullet/BulletMark.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/GameInfo/GiMissionTarget.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/AdvBase.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvCsdProjectCache.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/Advertise/AdvFolder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvModeManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/MenuInput.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealOption.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealStoryLibrary.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealTitle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/LoadingCsdProject.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Common/NowLoading.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealBattleMode.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvMessageManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/AdvRealSelectMode.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Math/ToRwMatrix.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/Cyber/ElecCircuitExit.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Advertise/fn_802C8308.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/TestNakazawa.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Boss/BossForceClear.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Event/EventPackList.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/RasterCache.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDisp.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDispCapsule.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDispBox.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDispLine.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDispCylinder.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Debug/DebugDispSphere.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/System/VertexFormats.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/GameInfo/GiGameOver.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle/SaveCycle.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle/SaveCycleCheckModule.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/SaveCycle/SaveCycleCheck.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/SaveCycle/SaveCycleLoad.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/SaveCycle/SaveCycleSave.cpp", cflags=cflags_guarded),
            Object(Matching, "Game/SaveCycle/SaveMessageManager.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BDHologram.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/Gadget/BlackComet/BDTrue.cpp", cflags=cflags_game_cpp),
            Object(Matching, "Game/CSD/fn_8035BA0C.cpp", cflags=cflags_csd),
            # Keep the overlapping strcpy only in matching builds.
            Object(
                Matching,
                "Game/CSD/csdAccess.cpp",
                cflags=cflags_csd if config.non_matching else [*cflags_csd, "-DSHADOW_MATCHING"],
            ),
            Object(Matching, "Game/CSD/csdMemoryAlloc.cpp", cflags=cflags_csd),
            # Current file system and its directory (original file name unknown).
            Object(Matching, "Game/CSD/csdFileSystem.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/fn_80361A24.cpp", cflags=cflags_csd),
            Object(Matching, "Game/CSD/csdPlatform.cpp", cflags=cflags_csd),
            # The units below that use -Cpp_exceptions on are those whose original object
            # carries extab/extabindex entries (C++ exception tables); the default is off.
            Object(
                Matching,
                "Game/System/TickCounter.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/System/Heap.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "Game/Math/Pi.cpp", cflags=cflags_game_cpp),
            # The math classes: matrix, matrix stack, plane, quaternion, random numbers and vectors.
            Object(Matching, "Game/Math/Matrix34.cpp", cflags=cflags_library_guarded),
            # Matching workaround: extab_padding writes the original's two padding bytes of the
            # constructor's exception action record (extab+0x26, ac 02 in all three regions). MWCC
            # fills that padding with leftover stack contents, so no compiler host reproduces it;
            # the code and the meaningful exception data match.
            Object(
                Matching,
                "Game/Math/MatrixStack.cpp",
                cflags=cflags_library,
                extab_padding=b"\xac\x02",
            ),
            Object(Matching, "Game/Math/Plane.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/Quat.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/RandomGenerator.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/Vector2.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/Vector3.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/Vector3Utility.cpp", cflags=cflags_library),
            Object(Matching, "Game/Math/ColorARGB.cpp", cflags=cflags_library),
            Object(Matching, "Game/Peripheral/PadManager.cpp", cflags=cflags_library),
            Object(
                Matching,
                "Game/Peripheral/Pad2MouseImplementor.cpp",
                cflags=cflags_game_cpp,
                # The read and destructor each have a retained unwind record.
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(
                Matching,
                "Game/Peripheral/Pad2KeyboardImplementor.cpp",
                cflags=cflags_guarded,
                extra_cflags=["-Cpp_exceptions on"],
            ),
            # File boundary inferred from the table operations and their unwind records.
            Object(Matching, "Game/System/RelocatableFile.cpp", cflags=cflags_library),
            # Matching workaround: -sdata 0 keeps the two-angle zero vector in .bss and
            # -sdata2 0 keeps both literals in .rodata. The defaults use .sbss and .sdata2
            # and shorten the code by 48 bytes. Revisit when the original file flags are known.
            Object(
                Matching,
                "Game/Math/Angle.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata 0", "-sdata2 0"],
            ),
            # SonicUSA::System::Random. Matching workaround: -sdata 0 and -sdata2 0; the target
            # keeps its doubles in .rodata and its RTTI record and twist table in .data. Revisit
            # when the original unit's flags are known.
            Object(
                Matching,
                "Game/Math/Random.cpp",
                cflags=cflags_library_guarded,
                extra_cflags=["-sdata 0", "-sdata2 0"],
            ),
            # Interpolation helpers. Matching workaround: the target keeps its float constants in
            # .rodata (-sdata2 0); revisit when the original unit's flags are known.
            Object(
                Matching,
                "Game/Math/Interpolation.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # Rotation and segment helpers (Matching workaround: float constants in .rodata,
            # -sdata2 0; revisit when the original unit's flags are known; <cmath> leaves the
            # double constants and statics of the inline std::sqrt/sqrtf and the weak copies
            # of the inline math functions and of operator*, which the link discards).
            Object(
                Matching,
                "Game/Math/Geometry.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # Motion integration (Matching workaround: float constants in .rodata, -sdata2 0;
            # revisit when the original unit's flags are known; <cmath> leaves the weak
            # sqrtf static locals, which the link discards).
            Object(
                Matching,
                "Game/Math/IntegrateMotion.cpp",
                cflags=cflags_game_cpp,
                extra_cflags=["-Cpp_exceptions on", "-sdata2 0"],
            ),
            # The motion library.
            Object(Matching, "Game/Motion/MotionBone.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/MotionMemory.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/MotionMatrix.cpp", cflags=cflags_library_guarded),
            Object(Matching, "Game/Motion/MotionPack.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/MotionCurve.cpp", cflags=cflags_library_guarded),
            # The control of motions. Ten of its functions reach the work arrays through one base
            # register, which the compiler does only for arrays of the same file.
            Object(Matching, "Game/Motion/MotionControl.cpp", cflags=cflags_library_guarded),
            Object(Matching, "Game/Motion/MotionQuat.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/MotionLib.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/StrIDTable.cpp", cflags=cflags_library),
            Object(Matching, "Game/Motion/MotionByteOrder.cpp", cflags=cflags_library_guarded),
            Object(Matching, "Game/Motion/MotionAram.cpp", cflags=cflags_library),
            Object(Matching, "Game/Effect/EffectObject.cpp", cflags=cflags_effect),
            Object(Matching, "Game/Effect/EffectArranger.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectParticle.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Effect/EffectRay.cpp", cflags=cflags_effect_guarded),
            Object(Matching, "Game/Sound/gcaxSndMemory.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043B25C.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043B5FC.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043BD80.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043D7B4.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043E2B4.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043EBFC.c", cflags=cflags_game_gcax),
            Object(Matching, "Game/Sound/fn_8043FB58.c", cflags=cflags_game_gcax),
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
                "PowerPC_EABI_Support/Runtime/Src/rtti.cp",
                # The unit's strings are not pooled: each of the four strings is a separate
                # aligned object at 0x80513BB0..0x80513BF4 in USA.
                cflags=[*cflags_eabi, "-str reuse,nopool,readonly"],
                extra_cflags=["-Cpp_exceptions on", "-RTTI on"],
            ),
            Object(
                Matching,
                "PowerPC_EABI_Support/Runtime/Src/NMWException.cp",
                extra_cflags=["-Cpp_exceptions on"],
            ),
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/runtime.c"),
            # Matching workaround: extab_padding writes the original's two unused bytes of
            # __unexpected's exception table (extab+0x36, 02 55 in all three regions). MWCC leaves
            # stack contents there, so no compiler host reproduces them.
            Object(
                Matching,
                "PowerPC_EABI_Support/Runtime/Src/Gecko_ExceptionPPC.cp",
                # The unit's strings are not pooled (each is its own aligned object).
                cflags=[*cflags_eabi, "-str reuse,nopool,readonly"],
                extra_cflags=["-Cpp_exceptions on", "-RTTI on"],
                extab_padding=b"\x02\x55",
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
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/k_tan.c"),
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
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_asin.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_atan2.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_fmod.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_log10.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/w_pow.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/e_sqrt.c"),
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common_Embedded/Math/Double_precision/common_float_wrappers.c"),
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
            Object(Matching, "PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/misc_io.c"),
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
            Object(Matching, "PowerPC_EABI_Support/Runtime/Src/__mem.c"),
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
        "cflags": cflags_cri,
        "objects": [
            Object(Matching, "CRI/cftcoladj.c"),
            Object(Matching, "CRI/cft_lib.c"),
            Object(Matching, "CRI/cmptime.c"),
            Object(Matching, "CRI/memcpyd.c"),
            Object(Matching, "CRI/memsetd.c"),
            Object(Matching, "CRI/mps_dec.c"),
            Object(Matching, "CRI/mps_del.c"),
            Object(Matching, "CRI/mps_get.c"),
            Object(Matching, "CRI/mps_lib.c"),
            Object(Matching, "CRI/mpv_deli.c"),
            Object(Matching, "CRI/mpv_emp.c"),
            Object(Matching, "CRI/mpv_err.c"),
            Object(Matching, "CRI/mpv_frm.c"),
            Object(Matching, "CRI/mpv_get.c"),
            Object(Matching, "CRI/mpv_bdec.c"),
            Object(Matching, "CRI/mpv_cdec.c"),
            Object(Matching, "CRI/mpv_dec.c"),
            Object(Matching, "CRI/mpv_hdec.c"),
            Object(Matching, "CRI/mpv_lib.c"),
            Object(Matching, "CRI/mpv_mc.c"),
            Object(Matching, "CRI/mpv_vlc.c"),
            Object(Matching, "CRI/mpvabdec.c"),
            Object(Matching, "CRI/muldiv.c"),
            Object(Matching, "CRI/uty_ppc.c"),
            Object(Matching, "CRI/muldivr.c"),
            Object(Matching, "CRI/uty_tmr.c"),
            Object(Matching, "CRI/rna_res.c"),
            Object(Matching, "CRI/sfx_set.c"),
            Object(Matching, "CRI/sfx_cnv.c"),
            Object(Matching, "CRI/sfx_inf.c"),
            Object(Matching, "CRI/sfx_lib.c"),
            Object(Matching, "CRI/sfx_alp.c"),
            Object(Matching, "CRI/sfx_zmv.c"),
            Object(Matching, "CRI/sfx_sud.c"),
            Object(Matching, "CRI/sud_lib.c"),
            Object(Matching, "CRI/dct_ac.c"),
            Object(Matching, "CRI/dct_ver.c"),
            Object(Matching, "CRI/dct_fsri.c"),
            Object(Matching, "CRI/rna_err.c"),
            Object(Matching, "CRI/sfd_pl2.c"),
            Object(Matching, "CRI/sfd_tmr.c"),
            Object(Matching, "CRI/adx_bahx.c"),
            Object(Matching, "CRI/adx_baif.c"),
            Object(Matching, "CRI/adx_amp.c"),
            Object(Matching, "CRI/adx_bau.c"),
            Object(Matching, "CRI/adx_bsc.c"),
            Object(Matching, "CRI/adx_bsps.c"),
            Object(Matching, "CRI/adx_bwav.c"),
            Object(Matching, "CRI/adx_crs.c"),
            Object(Matching, "CRI/adx_dcd.c"),
            Object(Matching, "CRI/adx_errs.c"),
            Object(Matching, "CRI/adx_fsvr.c"),
            Object(Matching, "CRI/adx_gc.c"),
            Object(Matching, "CRI/adx_inis.c"),
            Object(Matching, "CRI/adx_insh.c"),
            Object(Matching, "CRI/adx_rnaa.c"),
            Object(Matching, "CRI/adx_mgc.c"),
            Object(Matching, "CRI/adx_sugc.c"),
            Object(Matching, "CRI/adx_dcd3.c"),
            Object(Matching, "CRI/adx_dcd5.c"),
            Object(Matching, "CRI/adx_fini.c"),
            Object(Matching, "CRI/adx_fcch.c"),
            Object(Matching, "CRI/adx_fs.c"),
            Object(Matching, "CRI/cfg_lib.c"),
            Object(Matching, "CRI/cri_cvfs.c"),
            Object(Matching, "CRI/adx_xpnd.c"),
            Object(Matching, "CRI/adx_lsc.c"),
            Object(Matching, "CRI/adx_sje.c"),
            Object(Matching, "CRI/adx_stmc.c"),
            Object(Matching, "CRI/adx_tlk.c"),
            Object(Matching, "CRI/adx_tlk2.c"),
            Object(Matching, "CRI/adx_tsvr.c"),
            Object(Matching, "CRI/adx_sfa.c"),
            Object(Matching, "CRI/adx_sjd.c"),
            Object(Matching, "CRI/mwsfdfrm.c"),
            Object(Matching, "CRI/mwsfdsfx.c"),
            Object(Matching, "CRI/mwsfdply.c"),
            Object(Matching, "CRI/mwsfdcre.c"),
            Object(Matching, "CRI/mwsfdrna.c"),
            Object(Matching, "CRI/mwsfdsst.c"),
            Object(Matching, "CRI/mwsfdlib.c"),
            Object(Matching, "CRI/mwsfdsl.c"),
            Object(Matching, "CRI/mwsfdset.c"),
            Object(Matching, "CRI/mwsfdsvr.c"),
            Object(Matching, "CRI/mwsfx_ARGB8888PLN.c"),
            Object(Matching, "CRI/cftyp422_ppc.c"),
            Object(Matching, "CRI/cftfx.c"),
            Object(Matching, "CRI/mwsfdrsc.c"),
            Object(Matching, "CRI/mwsfdsvm.c"),
            Object(Matching, "CRI/mwstm.c"),
            Object(Matching, "CRI/mcp_not.c"),
            Object(Matching, "CRI/mpv_m2v.c"),
            Object(Matching, "CRI/mwsfdsee.c"),
            Object(Matching, "CRI/rna_crs.c"),
            Object(Matching, "CRI/ax_rna.c"),
            Object(Matching, "CRI/mpv_cmc.c"),
            Object(Matching, "CRI/sfd_con.c"),
            Object(Matching, "CRI/sfd_adxt.c"),
            Object(Matching, "CRI/sfd_aoap.c"),
            Object(Matching, "CRI/sfd_see.c"),
            Object(Matching, "CRI/sfd_set.c"),
            Object(Matching, "CRI/sfd_tim.c"),
            Object(Matching, "CRI/sfd_trn.c"),
            Object(Matching, "CRI/sfd_mpv.c"),
            Object(Matching, "CRI/sfd_mpvf.c"),
            Object(Matching, "CRI/sfd_ply.c"),
            Object(Matching, "CRI/sfd_buf.c"),
            Object(Matching, "CRI/sfd_hds.c"),
            Object(Matching, "CRI/sfd_pts.c"),
            Object(Matching, "CRI/sfh_main.c"),
            Object(Matching, "CRI/sfd_mem.c"),
            Object(Matching, "CRI/sfd_uo.c"),
            Object(Matching, "CRI/sfd_vom.c"),
            Object(Matching, "CRI/sfd_tst.c"),
            Object(Matching, "CRI/sfd_lib.c"),
            Object(Matching, "CRI/sfd_mps.c"),
            Object(Matching, "CRI/mpv_umc.c"),
            Object(Matching, "CRI/mpv_mcy.c"),
            Object(Matching, "CRI/lsc_err.c"),
            Object(Matching, "CRI/lsc_crs.c"),
            Object(Matching, "CRI/lsc.c"),
            Object(Matching, "CRI/lsc_ini.c"),
            Object(Matching, "CRI/lsc_svr.c"),
            Object(Matching, "CRI/sj_crs.c"),
            Object(Matching, "CRI/sj_mem.c"),
            Object(Matching, "CRI/sj_rbf.c"),
            Object(Matching, "CRI/sj_uni.c"),
            Object(Matching, "CRI/sj_utl.c"),
            Object(Matching, "CRI/sj_err.c"),
            Object(Matching, "CRI/svm.c"),
            Object(Matching, "CRI/mfci.c"),
            Object(Matching, "CRI/gcci.c"),
            Object(Matching, "CRI/gcci_sub.c"),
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


categorize_objects(config)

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
