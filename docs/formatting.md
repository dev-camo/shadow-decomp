# Formatting and linting

The C/C++ sources are checked by two tools:

- [clang-format](https://clang.llvm.org/docs/ClangFormat.html) for layout, configured in [`.clang-format`](/.clang-format).
- [cppcheck](https://cppcheck.sourceforge.io/) for bugs, with C checked as C89 and C++ as C++03.

`uv sync --locked` installs both into `.venv`, at the versions pinned in `uv.lock`. [`tools/lint.py`](/tools/lint.py) runs them. The [Lint workflow](/.github/workflows/lint.yml) runs the same script on every pull request.

- [Running the checks](#running-the-checks)
- [Style](#style)
- [Code clang-format must not touch](#code-clang-format-must-not-touch)
- [cppcheck](#cppcheck)
- [Portable builds](#portable-builds)
- [Settings](#settings)
- [Editors](#editors)
- [Upgrading clang-format](#upgrading-clang-format)

## Running the checks

```sh
uv run --locked python tools/lint.py                # check formatting, then run cppcheck
uv run --locked python tools/lint.py --fix          # reformat files in place, then run cppcheck
uv run --locked python tools/lint.py --format-only  # formatting only
uv run --locked python tools/lint.py --lint-only    # cppcheck only
uv run --locked python tools/lint.py src/Game       # only these files or directories
```

The script checks the `paths` in `[tool.lint]` (`src/` and `include/`). In a git checkout it skips files matched by `.gitignore`, so generated headers under `build/` are left alone.

It also reports bytes that are not valid UTF-8 and NUL bytes, which neither tool notices.

The script exits with status 1 if a file needs formatting, has such bytes, or cppcheck reports a problem.

## Style

[`.clang-format`](/.clang-format) keeps the layout the existing sources use:

```cpp
class Actor : public Base {
  public:
    Actor(int id, int flags) : mId(id), mFlags(flags) {}
    virtual ~Actor();

  private:
    int mId;
    std::vector<std::vector<int> > mGrid;
};

int Update(int state) {
    switch (state) {
    case 0:
        return 1;
    default:
        break;
    }
    return 0;
}
```

- Four spaces, no tabs. Lines wrap at 100 columns.
- Opening braces stay on the line of the statement.
- Pointers and references attach to the name: `char *name`.
- `Standard: c++03` keeps the space in `> >`, which MWCC needs.
- `#include` order is never changed. Include order decides the order of data such as `.sbss` and static initializers, so it has to match the original.
- Comments are never rewrapped, so address and offset notes stay on their lines.

## Code clang-format must not touch

Wrap code that clang-format would damage in `// clang-format off` and `// clang-format on`.

MWCC `asm` functions and blocks need this. Their instructions are one per line, and clang-format joins them into a single line that no longer assembles. The off comment can sit on the line after the opening brace, which keeps the function header formatted:

```c
asm void DCFlashInvalidate(void) {
    // clang-format off
    nofralloc
    mfspr r3, HID0
    ori r3, r3, 0x400
    mtspr HID0, r3
    blr
    // clang-format on
}
```

The off comment can also go above the function. Comments and directives such as `#pragma unused` may come between the brace and the off comment.

`tools/lint.py` looks for asm bodies that are not wrapped. It reports them as errors, and `--fix` leaves those files unformatted until they are wrapped. GCC-style `asm("...")` statements and asm prototypes need no wrapping.

Hand-aligned data tables are the other common case:

```c
// clang-format off
static const u8 sStageTable[] = {
    0x00, 0x01, 0x02, 0x03,
    0x04, 0x05, 0x06, 0x06,
};
// clang-format on
```

## cppcheck

cppcheck reads the sources without compiling them, so it needs no game files, compiler or `compile_commands.json`. The script runs it with:

- `--std=c89` for `.c` files and `--std=c++03` for C++ files.
- The `defines` in `[tool.lint]`: `__MWERKS__`, `__PPCGEKKO__` and the USA matching build's version and matching macros, so it reads the same `#ifdef` branches as that build. Only that one configuration is checked.
- `-I` for each of the `include_dirs` in `[tool.lint]`, the same include directories the build passes to the compiler.
- The `warning` and `portability` check groups, plus the errors cppcheck always reports. The `style` group is off: in decompiled code it mostly reports things that have to stay for the code to match.

Results are cached in `build/cppcheck/`, so later runs only recheck changed files.

### Handling a report

Fix the report when the fix leaves every object matching.
Decompiled code also keeps the original game's bugs, and cppcheck finds some of them.
Keep such code as it is when matching needs it, and suppress the report on the line above it, saying why:

```c
// Original bug: reads one past the end. Needed to match.
// cppcheck-suppress arrayIndexOutOfBounds
value = table[count];
```

When the original behaviour is undefined, such as a read of a field nothing has set, keep the original form for the matching build and give portable builds a defined one under `#ifndef SHADOW_MATCHING`:

```cpp
//! @bug The original reads field_0x10 before anything sets it.
#ifndef SHADOW_MATCHING
field_0x10 = 0;
#endif
total += field_0x10;
```

The ID is the word in brackets at the end of each report.

For a whole check, or for every file under a path, add a line to [`.cppcheck-suppressions`](/.cppcheck-suppressions):

```text
uninitvar:src/PowerPC_EABI_Support/*
```

That file turns off checks that don't fit matching decompilation, with the reason for each. Examples are constructors that leave members uninitialized because the original did, and classes with no copy constructor.

Its last section lists the findings in existing code that have not been reviewed yet, one line per check and file, so that the check passes and still covers new code. When you review a file, handle each of its findings as described above and delete its lines from that section. The review is tracked in #1865.

## Portable builds

Some code only matches in a form that is undefined or that other compilers reject. It then has a second form for builds without `SHADOW_MATCHING`, which the matching build never compiles. [`tools/portable.py`](/tools/portable.py) checks that form: Clang compiles the sources of the game, CRI and RenderWare for 32-bit PowerPC, without that macro. The [Portable build workflow](/.github/workflows/portable.yml) runs it for all three versions on every pull request.

It needs Clang and the library headers of a PowerPC toolchain, but no game files. On Ubuntu:

```sh
sudo apt install clang g++-powerpc-linux-gnu
uv run --locked python tools/portable.py                   # check the USA version
uv run --locked python tools/portable.py --version GUPJ8P  # check another version
uv run --locked python tools/portable.py src/CRI           # only these files or directories
```

The script reports errors and writes no objects. Warnings are off, except those about undefined behaviour, such as a missing `return` or an uninitialized value. They count as errors, because Clang optimizes on such code where the original compiler does not. The settings are in `[tool.portable]` in `pyproject.toml`. The `exclude` list there names the files with PowerPC assembly and intrinsics of the original compiler. They need no second form.

## Settings

The `[tool.lint]` table in `pyproject.toml` holds the settings. Besides `paths`, `include_dirs` and `defines`, it accepts these keys, shown with their defaults:

```toml
# Glob patterns to skip, relative to the project root. A directory skips
# everything under it.
exclude = []
# Language standards for cppcheck.
c_std = "c89"
cxx_std = "c++03"
# cppcheck check groups (--enable).
enable = ["warning", "portability"]
# Extra arguments passed to cppcheck.
cppcheck_args = []
```

## Editors

VS Code with the recommended clangd extension formats with `.clang-format`. To format on save, add `"editor.formatOnSave": true` to `.vscode/settings.json`.

Other editors that support [EditorConfig](https://editorconfig.org/) pick up the indentation, line endings and final newlines from [`.editorconfig`](/.editorconfig).

clangd and other editor plugins may use a different clang-format version from the one in `uv.lock`, and versions can disagree on small details. Point your editor at `.venv/bin/clang-format` (`.venv\Scripts\clang-format.exe` on Windows), or run `uv run --locked python tools/lint.py --fix` before committing.

## Upgrading clang-format

clang-format is pinned to an exact version in `pyproject.toml`, because other versions, minor releases included, can lay out the same code differently. To upgrade:

1. Change the version in `pyproject.toml` and run `uv lock`.
2. Run `uv run --locked python tools/lint.py --fix`.
3. Rebuild all three versions and check that every object still matches. Reformatting can move a line that uses `__LINE__`, such as an assert, and that changes the object's data. Keep such lines in place with `// clang-format off`.
4. Commit the version change and the reformatting together, and add the commit to `.git-blame-ignore-revs`.
