#!/usr/bin/env python3

###
# Format and lint the C/C++ sources.
#
# clang-format checks layout against .clang-format.
# cppcheck looks for bugs, with C files checked as C89 and C++ files as C++03.
#
# Usage:
#   uv run tools/lint.py                 # check formatting and lint everything
#   uv run tools/lint.py --fix           # reformat files in place, then lint
#   uv run tools/lint.py --format-only   # only check formatting
#   uv run tools/lint.py --lint-only     # only run cppcheck
#   uv run tools/lint.py src/foo.c       # check certain files or directories
#
# Settings are read from [tool.lint] in pyproject.toml. See docs/formatting.md.
###

import argparse
import fnmatch
import os
import re
import shutil
import subprocess
import sys
import tomllib
from pathlib import Path
from typing import Any, Dict, Iterable, List, Optional

ROOT = Path(__file__).resolve().parent.parent

C_EXTS = {".c"}
CXX_EXTS = {".cc", ".cp", ".cpp", ".cxx"}
HEADER_EXTS = {".h", ".hh", ".hpp", ".hxx", ".inl", ".tpp"}
SOURCE_EXTS = C_EXTS | CXX_EXTS

DEFAULTS: Dict[str, Any] = {
    # Directories (or files) to check. Missing ones are skipped.
    "paths": ["src", "include", "libs"],
    # Glob patterns, relative to the project root, to skip. A directory name
    # skips everything under it.
    "exclude": [],
    # Include directories passed to cppcheck. Globs are expanded.
    "include_dirs": ["include", "libs/*/include"],
    # C and C++ standards for cppcheck.
    "c_std": "c89",
    "cxx_std": "c++03",
    # Preprocessor defines for cppcheck. Only this configuration is checked.
    "defines": ["__MWERKS__", "__PPCGEKKO__"],
    # cppcheck check groups (--enable). `style` is left out by default:
    # decompiled code is full of things it reports that must stay to match.
    "enable": ["warning", "portability"],
    # Extra arguments passed to cppcheck as they are.
    "cppcheck_args": [],
}

# Files per tool invocation, to stay under command line length limits.
CHUNK = 200

# `asm void f() {`, `asm {`, `__asm {`, but not GCC-style `asm("...")`.
ASM_BLOCK = re.compile(r"\b(?:asm|__asm)\b(?!\s*(?:volatile\s*)?\()[^;]*(?:\{|$)")
FORMAT_OFF = re.compile(r"(?://|/\*)\s*clang-format\s+off\b")
FORMAT_ON = re.compile(r"(?://|/\*)\s*clang-format\s+on\b")
BLOCK_COMMENT = re.compile(r"/\*.*?\*/")


def load_config() -> Dict[str, Any]:
    config = dict(DEFAULTS)
    pyproject = ROOT / "pyproject.toml"
    if pyproject.is_file():
        with open(pyproject, "rb") as f:
            data = tomllib.load(f)
        user = data.get("tool", {}).get("lint", {})
        unknown = set(user) - set(DEFAULTS)
        if unknown:
            sys.exit(f"Unknown [tool.lint] keys: {', '.join(sorted(unknown))}")
        config.update(user)
    return config


def find_tool(name: str) -> str:
    # Prefer the copy uv installed next to this interpreter.
    bin_dir = Path(sys.executable).parent
    for candidate in (bin_dir / name, bin_dir / f"{name}.exe"):
        if candidate.is_file():
            return str(candidate)
    found = shutil.which(name)
    if found is None:
        sys.exit(
            f"{name} not found. Run `uv sync` and start this script with `uv run`."
        )
    return found


def is_excluded(rel: str, patterns: Iterable[str]) -> bool:
    for pattern in patterns:
        pattern = pattern.rstrip("/")
        if rel == pattern or rel.startswith(pattern + "/"):
            return True
        if fnmatch.fnmatchcase(rel, pattern):
            return True
    return False


def git_files() -> Optional[set]:
    # Files git tracks or would track: ignored (generated) files are skipped.
    try:
        result = subprocess.run(
            ["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
            cwd=ROOT,
            capture_output=True,
            check=True,
        )
    except (OSError, subprocess.CalledProcessError):  # fmt: skip
        return None  # Not a git checkout, or no git: check everything.
    return {ROOT / name for name in result.stdout.decode().split("\0") if name}


def collect_files(targets: List[str], exclude: List[str]) -> List[Path]:
    exts = SOURCE_EXTS | HEADER_EXTS
    known = git_files()
    files: List[Path] = []
    for target in targets:
        path = Path(target)
        if not path.is_absolute():
            path = ROOT / path
        if path.is_file():
            candidates: Iterable[Path] = [path]
        elif path.is_dir():
            candidates = sorted(p for p in path.rglob("*") if p.is_file())
        else:
            continue
        for file in candidates:
            if file.suffix.lower() not in exts:
                continue
            try:
                rel = file.resolve().relative_to(ROOT).as_posix()
            except ValueError:
                rel = file.as_posix()
            if is_excluded(rel, exclude):
                continue
            if known is not None and file.resolve() not in known:
                continue
            files.append(file)
    # Remove duplicates, keep order.
    return list(dict.fromkeys(files))


def chunks(items: List[str]) -> Iterable[List[str]]:
    for i in range(0, len(items), CHUNK):
        yield items[i : i + CHUNK]


def asm_body_guarded(lines: List[str], start: int) -> bool:
    # True if the asm block starting at `start` is safe from clang-format:
    # it is only a declaration, or `// clang-format off` comes before the
    # first line of the body that is not blank, a comment or a directive:
    #
    #   asm void f(void)
    #   {
    #       // A comment, or #pragma unused(x)
    #   #ifdef __MWERKS__ // clang-format off
    for i in range(start, min(start + 10, len(lines))):
        code = lines[i].split("//", 1)[0]
        brace = code.find("{")
        semicolon = code.find(";")
        if semicolon != -1 and (brace == -1 or semicolon < brace):
            return True  # A declaration, possibly spread over several lines.
        if brace == -1:
            continue
        if FORMAT_OFF.search(lines[i]):
            return True
        for line in lines[i + 1 :]:
            if FORMAT_OFF.search(line):
                return True
            text = line.strip()
            if not text or text.startswith(("//", "/*", "*", "#")):
                continue
            return False
        return False
    return False


def code_part(line: str) -> str:
    # The line without comments, so that the word "asm" in a comment is not
    # taken for an asm block. A line inside a block comment is left out whole.
    code = BLOCK_COMMENT.sub("", line.split("//", 1)[0])
    if code.lstrip().startswith(("/*", "*")):
        return ""
    return code


def unguarded_asm(file: Path) -> List[int]:
    # Return the lines of asm blocks that clang-format would rewrite.
    # MWCC asm is line-based, and clang-format joins its lines into one,
    # which breaks the build. The body must be inside a
    # `// clang-format off` ... `// clang-format on` region.
    with open(file, encoding="utf-8", errors="replace") as f:
        lines = f.readlines()
    found: List[int] = []
    disabled = False
    for i, line in enumerate(lines):
        if FORMAT_OFF.search(line):
            disabled = True
        elif FORMAT_ON.search(line):
            disabled = False
        elif not disabled and ASM_BLOCK.search(code_part(line)):
            code = code_part(line)
            if "{" in code and code.count("{") == code.count("}"):
                continue  # `asm { insn }` on one line: there is nothing to join.
            if not asm_body_guarded(lines, i):
                found.append(i + 1)
    return found


def encoding_errors(file: Path) -> List[str]:
    # Sources must be UTF-8 without NUL bytes. Neither clang-format nor
    # cppcheck reports bad bytes, and the build's Shift JIS conversion may
    # pass them on unnoticed.
    errors: List[str] = []
    for number, line in enumerate(file.read_bytes().split(b"\n"), 1):
        if b"\0" in line:
            errors.append(f"{number}: error: NUL byte")
        try:
            line.decode("utf-8")
        except UnicodeDecodeError:
            errors.append(f"{number}: error: invalid UTF-8")
    return errors


def run_clang_format(files: List[Path], fix: bool) -> bool:
    ok = True
    formattable: List[str] = []
    for file in files:
        name = os.path.relpath(file, ROOT)
        for error in encoding_errors(file):
            ok = False
            print(f"{name}:{error}")
        asm_lines = unguarded_asm(file)
        if asm_lines:
            ok = False
            for number in asm_lines:
                print(
                    f"{name}:{number}: error: asm block outside "
                    "`// clang-format off` / `// clang-format on`"
                )
            # Never let clang-format rewrite an unprotected asm block.
            if fix:
                print(f"{name}: not formatted until the asm block is wrapped")
                continue
        formattable.append(name)

    exe = find_tool("clang-format")
    for batch in chunks(formattable):
        if fix:
            cmd = [exe, "-i", "--style=file", "--fallback-style=none", *batch]
        else:
            # One report per file is enough to point at it.
            cmd = [exe, "--dry-run", "--Werror", "--ferror-limit=1"]
            cmd += ["--style=file", "--fallback-style=none"]
            cmd.extend(batch)
        if subprocess.run(cmd, cwd=ROOT).returncode != 0:
            ok = False
    return ok


def run_cppcheck(files: List[Path], config: Dict[str, Any], jobs: int) -> bool:
    sources = [
        os.path.relpath(f, ROOT) for f in files if f.suffix.lower() in SOURCE_EXTS
    ]
    if not sources:
        print("cppcheck: no source files to check")
        return True

    exe = find_tool("cppcheck")
    build_dir = ROOT / "build" / "cppcheck"
    build_dir.mkdir(parents=True, exist_ok=True)

    cmd = [
        exe,
        f"--std={config['c_std']}",
        f"--std={config['cxx_std']}",
        f"--enable={','.join(config['enable'])}",
        f"--cppcheck-build-dir={build_dir}",
        f"-j{jobs}",
        "--error-exitcode=1",
        "--inline-suppr",
        "--quiet",
        "--suppress=missingIncludeSystem",
        "--suppress=unmatchedSuppression",
        "--template={file}:{line}:{column}: {severity}: {message} [{id}]",
    ]
    suppressions = ROOT / ".cppcheck-suppressions"
    if suppressions.is_file():
        cmd.append(f"--suppressions-list={suppressions}")
    for pattern in config["include_dirs"]:
        for inc in sorted(ROOT.glob(pattern)):
            if inc.is_dir():
                cmd.append(f"-I{inc.relative_to(ROOT).as_posix()}")
    for define in config["defines"]:
        cmd.append(f"-D{define}")
    cmd.extend(config["cppcheck_args"])

    ok = True
    for batch in chunks(sources):
        if subprocess.run([*cmd, *batch], cwd=ROOT).returncode != 0:
            ok = False
    return ok


def main(argv: Optional[List[str]] = None) -> int:
    parser = argparse.ArgumentParser(
        description="Check C/C++ formatting (clang-format) and lint (cppcheck)."
    )
    parser.add_argument(
        "paths",
        nargs="*",
        help="files or directories to check (default: [tool.lint] paths)",
    )
    parser.add_argument("--fix", action="store_true", help="reformat files in place")
    group = parser.add_mutually_exclusive_group()
    group.add_argument(
        "--format-only", action="store_true", help="only run clang-format"
    )
    group.add_argument("--lint-only", action="store_true", help="only run cppcheck")
    parser.add_argument(
        "-j",
        "--jobs",
        type=int,
        default=os.cpu_count() or 1,
        help="cppcheck jobs (default: CPU count)",
    )
    args = parser.parse_args(argv)

    # Keep our messages in order with the tools' output.
    sys.stdout.reconfigure(line_buffering=True)  # type: ignore[union-attr]

    config = load_config()
    files = collect_files(args.paths or config["paths"], config["exclude"])
    if not files:
        print("No C/C++ files to check")
        return 0

    ok = True
    if not args.lint_only:
        action = "formatting" if args.fix else "checking"
        print(f"clang-format: {action} {len(files)} files")
        if not run_clang_format(files, args.fix):
            ok = False
            if not args.fix:
                print("Formatting differs. Run `uv run tools/lint.py --fix` to fix it.")
    if not args.format_only:
        print("cppcheck: linting")
        if not run_cppcheck(files, config, args.jobs):
            ok = False

    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
