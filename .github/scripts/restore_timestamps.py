#!/usr/bin/env python3

###
# Restores the file times that ninja needs to reuse a cached build.
#
# Ninja compiles a file when it is newer than its object. A checkout gives every
# file the current time, so ninja would compile everything. This script compares
# the contents with those that the cached build was made from. A file that is still
# the same gets back the time it had then. Every other file gets the current time,
# which is later than that of every cached object. No date in Git plays a part.
#
# A file also counts as changed if it includes a changed, new or removed file.
# Ninja misses two of these cases:
# - With -MMD the compiler leaves headers from its system paths (after -I-) out of
#   the dependency file. The Dolphin SDK files find all of their headers there.
# - A new header can be found in place of another one.
# Includes are compared by file name only, the directory plays no part.
#
# Usage, between the restore of the cache and the build:
#   python3 .github/scripts/restore_timestamps.py
###

import hashlib
import json
import os
import re
import shutil
import subprocess
import time
from pathlib import Path
from typing import Dict, List, Set, Tuple

BUILD_DIR = Path("build")
NINJA_LOGS = [Path(".ninja_deps"), Path(".ninja_log")]

# The hash and the time of every tracked file. It is cached together with the build.
FILE_LIST = BUILD_DIR / "timestamps.json"

# An #include, or an .include in assembly. The name is empty if a macro gives it.
INCLUDE = re.compile(
    rb'(?:#[ \t]*|^[ \t]*\.)include\b(?:[ \t]*["<]([^">\n]*))?', re.MULTILINE
)


def tracked_files() -> List[str]:
    output = subprocess.run(["git", "ls-files", "-z"], capture_output=True, check=True)
    return output.stdout.decode().split("\0")[:-1]


def file_name(path: str) -> str:
    """Returns the last part of a path in lower case, as the compiler ignores case."""
    return path.replace("\\", "/").split("/")[-1].lower()


def load_file_list(now: int) -> Dict[str, Tuple[str, int]]:
    """Returns the file list of the cached build. Removes a build that is of no use."""
    if FILE_LIST.is_file():
        # The clocks of two runners can differ. A changed file has to be newer than
        # every object.
        newest = max(path.stat().st_mtime_ns for path in BUILD_DIR.rglob("*"))
        if newest < now:
            return json.loads(FILE_LIST.read_text(encoding="utf-8"))

    print("No cached build to reuse")
    if BUILD_DIR.exists():
        shutil.rmtree(BUILD_DIR)
    for log in NINJA_LOGS:
        log.unlink(missing_ok=True)
    return {}


def files_that_include(names: Set[str], includes: Dict[str, Set[str]]) -> Set[str]:
    """Returns the files that include one of the names, directly or through others."""
    found: Set[str] = set()
    while True:
        new = {path for path in includes.keys() - found if includes[path] & names}
        if not new:
            return found
        found |= new
        names = names | {file_name(path) for path in new}


def main() -> None:
    hashes: Dict[str, str] = {}
    includes: Dict[str, Set[str]] = {}
    for path in tracked_files():
        contents = Path(path).read_bytes()
        hashes[path] = hashlib.sha256(contents).hexdigest()
        # Documentation and Python scripts only mention includes in their text.
        if not path.endswith((".md", ".py")):
            includes[path] = {
                file_name(name.decode(errors="replace"))
                for name in INCLUDE.findall(contents)
            }

    now = time.time_ns()
    cached = load_file_list(now)
    removed = cached.keys() - hashes.keys()
    changed = {
        path
        for path, digest in hashes.items()
        if path not in cached or cached[path][0] != digest
    }
    # An include without a name can mean any file, so it always counts as changed.
    changed_names = {file_name(path) for path in changed | removed} | {""}
    affected = files_that_include(changed_names, includes) - changed
    print(
        f"{len(changed)} of {len(hashes)} files are new or changed, {len(removed)} "
        f"were removed, and {len(affected)} more include one of them"
    )

    file_list: Dict[str, Tuple[str, int]] = {}
    for path, digest in hashes.items():
        is_same = path not in changed and path not in affected
        timestamp = cached[path][1] if is_same else now
        os.utime(path, ns=(timestamp, timestamp))
        file_list[path] = (digest, timestamp)

    BUILD_DIR.mkdir(exist_ok=True)
    FILE_LIST.write_text(json.dumps(file_list), encoding="utf-8")


if __name__ == "__main__":
    main()
