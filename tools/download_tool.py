#!/usr/bin/env python3

###
# Downloads various tools from GitHub releases.
#
# Usage:
#   python3 tools/download_tool.py wibo build/tools/wibo --tag 1.0.0
#   python3 tools/download_tool.py mweppc build/mweppc --tag initial2
#
# If changes are made, please submit a PR to
# https://github.com/encounter/dtk-template
###

import argparse
import io
import os
import platform
import shutil
import stat
import sys
import tarfile
import urllib.request
import zipfile
from typing import Callable, Dict, Optional
from pathlib import Path


def binutils_url(tag):
    uname = platform.uname()
    system = uname.system.lower()
    arch = uname.machine.lower()
    if system == "darwin":
        system = "macos"
        arch = "universal"
    elif arch == "amd64":
        arch = "x86_64"

    repo = "https://github.com/encounter/gc-wii-binutils"
    return f"{repo}/releases/download/{tag}/{system}-{arch}.zip"


def compilers_url(tag: str) -> str:
    return f"https://files.decomp.dev/compilers_{tag}.zip"


def ps2_binutils_url(tag: str) -> str:
    system = platform.system()
    machine = platform.machine().lower()
    if machine == "amd64":
        machine = "x86_64"
    archives = {
        ("Linux", "x86_64"): "linux-x86-64.tar.gz",
        ("Darwin", "arm64"): "macos-arm64.tar.gz",
        ("Windows", "x86_64"): "windows-x86-64.zip",
    }
    archive = archives.get((system, machine))
    if archive is None:
        sys.exit(f"No prebuilt PS2 binutils for {system} {machine}. Use --binutils.")
    name = "binutils-mips-ps2-decompals"
    repo = f"https://github.com/decompals/{name}"
    return f"{repo}/releases/download/{tag}/{name}-{archive}"


def mwcps2_url(tag: str) -> str:
    repo = "https://github.com/decompme/compilers"
    return f"{repo}/releases/download/compilers/mwcps2-{tag}.tar.gz"


def dtk_url(tag: str) -> str:
    uname = platform.uname()
    suffix = ""
    system = uname.system.lower()
    if system == "darwin":
        system = "macos"
    elif system == "windows":
        suffix = ".exe"
    arch = uname.machine.lower()
    if arch == "amd64":
        arch = "x86_64"

    repo = "https://github.com/encounter/decomp-toolkit"
    return f"{repo}/releases/download/{tag}/dtk-{system}-{arch}{suffix}"


# Hosts with a prebuilt mwcc-tools release.
MWCC_TOOLS_TARGETS = {
    ("linux", "x86_64"): "x86_64-unknown-linux-gnu",
    ("windows", "x86_64"): "x86_64-pc-windows-msvc",
    ("darwin", "arm64"): "aarch64-apple-darwin",
}


def mwcc_tools_target() -> Optional[str]:
    uname = platform.uname()
    arch = uname.machine.lower()
    if arch == "amd64":
        arch = "x86_64"
    elif arch == "aarch64":
        arch = "arm64"
    return MWCC_TOOLS_TARGETS.get((uname.system.lower(), arch))


def mwcc_tools_url(tag: str) -> str:
    target = mwcc_tools_target()
    if target is None:
        uname = platform.uname()
        sys.exit(f"mwcc-tools has no release for {uname.system} {uname.machine}")
    repo = "https://github.com/PrimeDecomp/mwcc-tools"
    version = tag.removeprefix("v")
    return f"{repo}/releases/download/{tag}/mwcc-tools-{version}-{target}.zip"


# Native builds of the GC 2.x compilers. Linux x86 only.
def mweppc_url(tag: str) -> str:
    repo = "https://github.com/doldecomp/mweppc"
    return f"{repo}/releases/download/{tag}/mweppc-linux.tar.gz"


def objdiff_cli_url(tag: str) -> str:
    uname = platform.uname()
    suffix = ""
    system = uname.system.lower()
    if system == "darwin":
        system = "macos"
    elif system == "windows":
        suffix = ".exe"
    arch = uname.machine.lower()
    if arch == "amd64":
        arch = "x86_64"

    repo = "https://github.com/encounter/objdiff"
    # Use the fork until an official release fixes the fuzzy score calculation (#3503).
    # The fork has no macOS binaries.
    if tag == "v3.8.3-fuzzyfix.1":
        if system == "macos":
            tag = "v3.8.3"
        else:
            repo = "https://github.com/dev-camo/objdiff"
    return f"{repo}/releases/download/{tag}/objdiff-cli-{system}-{arch}{suffix}"


def sjiswrap_url(tag: str) -> str:
    repo = "https://github.com/encounter/sjiswrap"
    return f"{repo}/releases/download/{tag}/sjiswrap-windows-x86.exe"


def wibo_url(tag: str) -> str:
    uname = platform.uname()
    arch = uname.machine.lower()
    system = uname.system.lower()
    if system == "darwin":
        arch = "macos"

    repo = "https://github.com/decompals/wibo"
    return f"{repo}/releases/download/{tag}/wibo-{arch}"


TOOLS: Dict[str, Callable[[str], str]] = {
    "binutils": binutils_url,
    "ps2-binutils": ps2_binutils_url,
    "compilers": compilers_url,
    "dtk": dtk_url,
    "mwcc-tools": mwcc_tools_url,
    "mweppc": mweppc_url,
    "mwcps2": mwcps2_url,
    "objdiff-cli": objdiff_cli_url,
    "sjiswrap": sjiswrap_url,
    "wibo": wibo_url,
}


def download(url, response, output) -> None:
    if url.endswith(".zip"):
        data = io.BytesIO(response.read())
        with zipfile.ZipFile(data) as f:
            f.extractall(output)
        # Make all files executable
        for root, _, files in os.walk(output):
            for name in files:
                os.chmod(os.path.join(root, name), 0o755)
        output.touch(mode=0o755)  # Update dir modtime
    elif url.endswith(".tar.gz"):
        data = io.BytesIO(response.read())
        with tarfile.open(fileobj=data, mode="r:gz") as f:
            # The "data" filter rejects members that would land outside output
            f.extractall(output, filter="data")
        output.touch(mode=0o755)  # Update dir modtime
    else:
        with open(output, "wb") as f:
            shutil.copyfileobj(response, f)
        st = os.stat(output)
        os.chmod(output, st.st_mode | stat.S_IEXEC)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("tool", help="Tool name")
    parser.add_argument("output", type=Path, help="output file path")
    parser.add_argument("--tag", help="GitHub tag", required=True)
    args = parser.parse_args()

    url = TOOLS[args.tool](args.tag)
    output = Path(args.output)

    print(f"Downloading {url} to {output}")
    req = urllib.request.Request(url, headers={"User-Agent": "Mozilla/5.0"})
    try:
        with urllib.request.urlopen(req) as response:
            download(url, response, output)
    except urllib.error.URLError as e:
        if str(e).find("CERTIFICATE_VERIFY_FAILED") == -1:
            raise e
        try:
            import certifi
            import ssl
        except ImportError:
            parser.exit(
                1,
                '"certifi" module not found. Please install it using '
                '"python -m pip install certifi"; refusing to download without TLS verification.\n',
            )

        with urllib.request.urlopen(
            req, context=ssl.create_default_context(cafile=certifi.where())
        ) as response:
            download(url, response, output)


if __name__ == "__main__":
    main()
