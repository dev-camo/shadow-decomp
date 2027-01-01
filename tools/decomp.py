#!/usr/bin/env python3

###
# Runs m2c on a function from the assembly that decomp-toolkit or splat wrote to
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
import json
import re
import subprocess
import sys
import tempfile
from contextlib import ExitStack
from pathlib import Path
from typing import Dict, List, Tuple

sys.path.insert(0, str(Path(__file__).resolve().parent))
from versions import PS2_VERSIONS, detect_version  # noqa: E402

ROOT = Path(__file__).resolve().parent.parent

DEFINITION_RE = re.compile(
    r'^(\.fn|\.obj|glabel|dlabel)\s+(?:"([^"]+)"|([^\s,]+))(?:,[ \t]*(local)\b)?',
    re.MULTILINE,
)
TOKEN_RE = re.compile(r'"([^"]+)"|([A-Za-z_$?@][\w$?.@]*)')
RELOC_RE = re.compile(r"@(ha|h|l|sda21|sda2)$")
SPLAT_INSN = r"[ \t]*/\* [0-9A-F]+ [0-9A-F]+ [0-9A-F]+ \*/[ \t]+"
TAIL_CALL_RE = re.compile(
    rf"^(?P<jump>{SPLAT_INSN}j[ \t]+(?!\.L)\S.*)\n"
    rf"(?P<slot>{SPLAT_INSN}(?!nop\b)\S.*)$",
    re.MULTILINE,
)


def die(msg: str) -> None:
    sys.exit(f"error: {msg}")


def assembly_files(asm_dir: Path) -> List[Path]:
    manifest = asm_dir.parent / "config.json"
    if manifest.is_file():
        # A rename or folder move can leave an older copy of the same
        # functions on disk. Both splitters list the current files here.
        units = json.loads(manifest.read_text(encoding="utf-8"))["units"]
        return sorted(asm_dir / Path(u["name"]).with_suffix(".s") for u in units)
    return sorted(asm_dir.rglob("*.s"))


def index_asm(paths: List[Path]) -> Tuple[Dict[str, List[Path]], Dict[str, Path]]:
    """Index all functions and the data other files can refer to."""
    functions: Dict[str, List[Path]] = {}
    objects: Dict[str, Path] = {}
    for path in paths:
        if not path.is_file():
            die(f"{path} is missing, rerun the split")
        text = path.read_text(encoding="utf-8", errors="replace")
        for m in DEFINITION_RE.finditer(text):
            name = m.group(2) or m.group(3)
            if m.group(1) in (".fn", "glabel"):
                functions.setdefault(name, []).append(path)
            elif not m.group(4):
                # Local tables can have the same name in unrelated files.
                # The file containing the function already defines its own copy.
                objects.setdefault(name, path)
    return functions, objects


def function_body(path: Path, name: str) -> str:
    text = path.read_text(encoding="utf-8", errors="replace")
    m = re.search(
        rf'^(?:\.fn|glabel)\s+"?{re.escape(name)}"?(?=[,\s]).*?^(?:\.endfn|endlabel)\b',
        text,
        re.MULTILINE | re.DOTALL,
    )
    return m.group(0) if m else ""


def ps2_assembly(path: Path, temp: Path, target: str) -> Path:
    # m2c reads .text.* as instructions but skips .init. Keep the assembler input intact.
    text = path.read_text(encoding="utf-8", errors="replace")
    adjusted = text.replace(".section .init,", ".section .text.init,")
    if target.split("-")[0] == "mipsee":
        # splat prints registers 8 through 11 as $t0 through $t3. The Emotion
        # Engine passes arguments in them, and m2c calls them $a4 through $a7.
        # Preserve quoted symbols and string literals.
        aliases = {"$t0": "$a4", "$t1": "$a5", "$t2": "$a6", "$t3": "$a7"}
        adjusted = re.sub(
            r'"(?:\\.|[^"\\])*"|\$t[0-3]\b',
            lambda m: aliases.get(m[0], m[0]),
            adjusted,
        )
        # m2c expands a tail jump into a call and return, skipping the delay slot.
        # Execute that instruction before the jump so the callee sees its arguments.
        adjusted = TAIL_CALL_RE.sub(r"\g<slot>\n\g<jump>\n    nop", adjusted)
    if adjusted == text:
        return path
    temp.write_text(adjusted, encoding="utf-8")
    return temp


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
        help="read functions from this assembly file, or decompile the whole file",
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
        help="m2c target (GameCube: ppc-mwcc-c++, PS2: mipsee-mwcc-c++)",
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

    version = detect_version(ROOT, args.version, include_ps2=True)
    target = args.target or (
        "mipsee-mwcc-c++" if version in PS2_VERSIONS else "ppc-mwcc-c++"
    )
    asm_path = args.build_dir / version / "asm"
    asm_dir = ROOT / asm_path
    if not asm_dir.is_dir():
        die(f"{asm_path} not found, run the build first")
    paths = assembly_files(asm_dir)
    functions, objects = index_asm(paths)

    def add_data(text: str) -> None:
        if args.no_data:
            return
        for quoted, bare in TOKEN_RE.findall(text):
            data_file = objects.get(quoted or RELOC_RE.sub("", bare))
            if data_file is not None and data_file not in files:
                # m2c keeps the last definition of a name. Give the selected
                # file's local symbols precedence over the files added for data.
                files.insert(0, data_file)

    files: List[Path] = []
    unit = None
    if args.unit:
        wanted = args.unit.removesuffix(".s")
        units = [
            p
            for p in paths
            if p.relative_to(asm_dir).with_suffix("").as_posix() == wanted
            or p.stem == wanted
        ]
        if len(units) != 1:
            die(f"`{args.unit}` matches {len(units)} files in {asm_path}")
        unit = units[0]
        files.append(unit)
        if not args.functions:
            add_data(unit.read_text(encoding="utf-8", errors="replace"))
    elif not args.functions:
        die("pass a function name or --unit")
    for name in args.functions:
        found = functions.get(name, [])
        if unit:
            found = [p for p in found if p == unit]
        if not found:
            die(f"no function named `{name}` in {args.unit or asm_path}")
        if len(found) > 1:
            listed = ", ".join(p.relative_to(asm_dir).as_posix() for p in found)
            die(f"`{name}` is defined in {listed}. Select one with --unit")
        path = found[0]
        if path not in files:
            files.append(path)
        add_data(function_body(path, name))

    if importlib.util.find_spec("m2c") is None:
        die("m2c is not installed, run `uv sync --locked --group decomp`")

    # Without -f, m2c also prints the functions of files added for data.
    selected = args.functions
    if unit and not selected and len(files) > 1:
        selected = [name for name, paths in functions.items() if unit in paths]
        if not selected:
            die(f"no functions in {args.unit}")

    cmd = [sys.executable, "-m", "m2c.main", "--target", target]
    for name in selected:
        cmd += ["--function", name]
    for context in args.context:
        cmd += ["--context", context]
    with ExitStack() as stack:
        if version in PS2_VERSIONS:
            folder = Path(stack.enter_context(tempfile.TemporaryDirectory()))
            files = [
                ps2_assembly(f, folder / f"{i}.s", target) for i, f in enumerate(files)
            ]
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
