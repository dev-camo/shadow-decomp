#!/usr/bin/env python3

###
# Compile the sources with Clang for 32-bit PowerPC, without SHADOW_MATCHING.
#
# Some code only matches the original in a form that is undefined or that only
# the original compiler accepts. The source then has another form for builds
# without SHADOW_MATCHING. The matching build never compiles that form, so
# this script checks it. It writes no objects and needs no game files.
#
# Usage:
#   uv run tools/portable.py                            # check the USA version
#   uv run tools/portable.py --version GUPJ8P           # check another version
#   uv run tools/portable.py src/CRI src/Game/System/Task.cpp  # check certain files
#
# It needs Clang and the headers of a PowerPC toolchain. On Ubuntu:
#   sudo apt install clang g++-powerpc-linux-gnu
#
# Settings are read from [tool.portable] in pyproject.toml.
###

import argparse
import os
import subprocess
import sys
import tomllib
from concurrent.futures import ThreadPoolExecutor
from functools import partial
from pathlib import Path
from typing import List, Optional

from lint import CXX_EXTS, ROOT, SOURCE_EXTS, collect_files

# A version's place in this list is its BUILD_VERSION, as in configure.py.
VERSIONS = ["GUPE8P", "GUPJ8P", "GUPP8P"]


def compiles(command: List[str], config: dict, source: Path) -> bool:
    std_flags = config["cxx_flags" if source.suffix in CXX_EXTS else "c_flags"]
    result = subprocess.run(
        [*command, *std_flags, source.relative_to(ROOT).as_posix()],
        cwd=ROOT,
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        print(result.stderr)
    return result.returncode == 0


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Compile the sources without SHADOW_MATCHING for PowerPC."
    )
    parser.add_argument(
        "paths",
        nargs="*",
        help="files or directories to check (default: [tool.portable] paths)",
    )
    parser.add_argument(
        "--version", choices=VERSIONS, default=VERSIONS[0], help="game version"
    )
    parser.add_argument("--clang", default="clang", help="path to Clang")
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=os.cpu_count() or 1,
        help="parallel compilers (default: CPU count)",
    )
    args = parser.parse_args(argv)

    with open(ROOT / "pyproject.toml", "rb") as f:
        config = tomllib.load(f)["tool"]["portable"]
    command = [
        args.clang,
        *config["flags"],
        f"-DBUILD_VERSION={VERSIONS.index(args.version)}",
        f"-DVERSION_{args.version}",
    ]
    files = collect_files(args.paths or config["paths"], config["exclude"])
    sources = [file for file in files if file.suffix in SOURCE_EXTS]

    with ThreadPoolExecutor(args.jobs) as pool:
        results = list(pool.map(partial(compiles, command, config), sources))
    print(f"{args.version}: {results.count(True)} of {len(results)} files compile")
    return 0 if all(results) else 1


if __name__ == "__main__":
    sys.exit(main())
