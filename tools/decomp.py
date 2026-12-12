#!/usr/bin/env python3

###
# Runs m2c on a function from the assembly that decomp-toolkit wrote to
# build/GAMEID/asm.
#
# Finds the .s file that holds the function, adds the files that define the
# data it refers to (so m2c can see float constants, strings and jump tables),
# and prints a first C draft.
#
# Usage:
#   uv run --group decomp tools/decomp.py fn_80001234
#   uv run --group decomp tools/decomp.py --unit path/to/file -o draft.c
#   uv run --group decomp tools/decomp.py fn_80001234 --context ctx.c -- --stack-structs
#
# Anything after `--` goes to m2c unchanged. See `uv run --group decomp m2c --help`.
###

import argparse
import importlib.util
import re
import subprocess
import sys
from pathlib import Path
from typing import Dict, List, Tuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
from versions import detect_version  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

DEFINITION_RE = re.compile(r'^\.(fn|obj)\s+(?:"([^"]+)"|([^\s,]+))', re.MULTILINE)
TOKEN_RE = re.compile(r'"([^"]+)"|([A-Za-z_$?@][\w$?.@]*)')
RELOC_RE = re.compile(r"@(ha|h|l|sda21|sda2)$")


def die(msg: str) -> None:
    sys.exit(f"error: {msg}")


def index_asm(asm_dir: Path) -> Tuple[Dict[str, List[Path]], Dict[str, Path]]:
    """Maps function names and data symbol names to the files that define them."""
    functions: Dict[str, List[Path]] = {}
    objects: Dict[str, Path] = {}
    for path in sorted(asm_dir.rglob("*.s")):
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in DEFINITION_RE.finditer(text):
            name = m.group(2) or m.group(3)
            if m.group(1) == "fn":
                functions.setdefault(name, []).append(path)
            else:
                objects.setdefault(name, path)
    return functions, objects


def function_body(path: Path, name: str) -> str:
    text = path.read_text(encoding="utf-8", errors="replace")
    m = re.search(
        rf'^\.fn\s+"?{re.escape(name)}"?,.*?^\.endfn\b', text, re.MULTILINE | re.DOTALL
    )
    return m.group(0) if m else ""


def main() -> None:
    parser = argparse.ArgumentParser(
        description="Run m2c on functions from build/GAMEID/asm.",
        epilog="Arguments after `--` are passed to m2c.",
    )
    parser.add_argument(
        "functions", nargs="*", help="function names, as in symbols.txt"
    )
    parser.add_argument(
        "-u",
        "--unit",
        metavar="NAME",
        help="decompile a whole assembly file, for example path/to/file",
    )
    parser.add_argument(
        "-v",
        "--version",
        metavar="GAMEID",
        help="game version (default: $DTK_VERSION, else the default in configure.py)",
    )
    parser.add_argument(
        "-t",
        "--target",
        default="ppc-mwcc-c++",
        help="m2c target, use ppc-mwcc-c for C code (default: ppc-mwcc-c++)",
    )
    parser.add_argument(
        "-c",
        "--context",
        action="append",
        default=[],
        metavar="FILE",
        help="preprocessed C context file, can be repeated",
    )
    parser.add_argument(
        "--no-data",
        action="store_true",
        help="do not add the files that define referenced data",
    )
    parser.add_argument("-o", "--output", metavar="FILE", help="write to FILE")
    parser.add_argument(
        "--build-dir",
        type=Path,
        default=Path("build"),
        help="base build directory (default: build)",
    )

    argv = sys.argv[1:]
    extra: List[str] = []
    if "--" in argv:
        split = argv.index("--")
        argv, extra = argv[:split], argv[split + 1 :]
    args = parser.parse_args(argv)

    asm_dir = ROOT / args.build_dir / detect_version(ROOT, args.version) / "asm"
    if not asm_dir.is_dir():
        die(f"{asm_dir.relative_to(ROOT)} not found, run the build first")
    functions, objects = index_asm(asm_dir)

    def add_data(text: str) -> None:
        if args.no_data:
            return
        for quoted, bare in TOKEN_RE.findall(text):
            data_file = objects.get(quoted or RELOC_RE.sub("", bare))
            if data_file is not None and data_file not in files:
                files.append(data_file)

    files: List[Path] = []
    if args.unit:
        wanted = args.unit.removesuffix(".s")
        units = [
            p
            for p in sorted(asm_dir.rglob("*.s"))
            if p.relative_to(asm_dir).with_suffix("").as_posix() == wanted
            or p.stem == wanted
        ]
        if len(units) != 1:
            die(
                f"`{args.unit}` matches {len(units)} files in {asm_dir.relative_to(ROOT)}"
            )
        files.append(units[0])
        add_data(units[0].read_text(encoding="utf-8", errors="replace"))
    elif not args.functions:
        die("pass a function name or --unit")
    for name in args.functions:
        found = functions.get(name)
        if not found:
            die(f"no function named `{name}` in {asm_dir.relative_to(ROOT)}")
        if len(found) > 1:
            listed = ", ".join(p.name for p in found)
            print(f"note: `{name}` is defined in {listed}", file=sys.stderr)
        for path in found:
            if path not in files:
                files.append(path)
            add_data(function_body(path, name))

    if importlib.util.find_spec("m2c") is None:
        die("m2c is not installed, run `uv sync --locked --group decomp`")

    cmd = [sys.executable, "-m", "m2c.main", "--target", args.target]
    for name in args.functions:
        cmd += ["--function", name]
    for context in args.context:
        cmd += ["--context", context]
    cmd += extra + [str(f) for f in files]

    try:
        result = subprocess.run(cmd, capture_output=bool(args.output), text=True)
    except FileNotFoundError:
        die("could not start Python to run m2c")
    if args.output:
        sys.stderr.write(result.stderr)
        if result.returncode == 0:
            Path(args.output).write_text(result.stdout, encoding="utf-8")
            print(f"Wrote {args.output}")
    sys.exit(result.returncode)


if __name__ == "__main__":
    main()
