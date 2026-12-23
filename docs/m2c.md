# m2c

[m2c](https://github.com/matt-kempster/m2c) turns PowerPC assembly into a rough C draft. `tools/decomp.py` runs it on the assembly that decomp-toolkit writes to `build/<VERSION>/asm` during the build (`GUPE8P`, `GUPJ8P`, or `GUPP8P`, defaulting to `GUPE8P`).

## Setup

`m2c` is in the optional `decomp` uv dependency group so normal builds and CI do not need it:

```sh
uv sync --locked --group decomp
```

Because `pyghidra` in the same group pins `jpype1<1.8`, which currently ships prebuilt wheels up to Python 3.14, pass `--python 3.14` if `uv` selects Python 3.15 or newer:

```sh
uv sync --locked --group decomp --python 3.14
```

## When to use it

Use m2c when a function or a whole file has no source yet. Cleaning up the draft with the project's real types, fields, and inline helpers usually gets a function close to matching.

Skip it for a function that is already written and nearly matches. There the objdiff view of the remaining differences tells you more than a new draft.

If a file has no headers, classes, or declarations yet, recover that structure before decompiling function bodies.

## Decompiling a function

Build the project once so the assembly exists, then pass a function name from `symbols.txt`:

```sh
uv run --group decomp tools/decomp.py _rpCollTreeDestroy
```

For C units (`src/rw/`, `src/CRI/`, `src/dolphin/`, `src/PowerPC_EABI_Support/`), pass `-t ppc-mwcc-c`:

```sh
uv run --group decomp tools/decomp.py -t ppc-mwcc-c _rpCollTreeDestroy
```

The script finds the `.s` file that defines the function and passes it to m2c with `-f`. m2c then prints the function along with declarations and initial values for the globals it uses (`--globals=used`, its default).

The script also adds the files that define the data the function refers to, so m2c can print string literals, float constants, jump tables, and initial values. Without them those show up as `extern` declarations. Pass `--no-data` to leave the extra files out.

Several functions can go in one call, which lets m2c share inferred struct layouts between them:

```sh
uv run --group decomp tools/decomp.py _rpCollTreeDestroy RpDMorphAnimationDestroy -o build/draft.c
```

Mangled C++ names with `<` or `>` in them need quotes:

```sh
uv run --group decomp tools/decomp.py "Create__Q37Vehicle8BirdBase7AirBoltFi"
```

## Decompiling a whole unit

`--unit` takes the path of an assembly file below `build/<VERSION>/asm`, without the extension, and decompiles every function in it:

```sh
uv run --group decomp tools/decomp.py --unit rw/plugin/collis/ctdata -o build/file_draft.c
```

Write large drafts to a file under `build/` so they stay out of the repository.

## Options

| Option | Meaning |
| --- | --- |
| `-v GAMEID` | Game version (`GUPE8P`, `GUPJ8P`, or `GUPP8P`). See [Game versions](ghidra.md#game-versions) for the default. |
| `-u NAME` | Decompile a whole assembly file. |
| `-t TARGET` | m2c target. The default is `ppc-mwcc-c++`. Use `ppc-mwcc-c` for C code. |
| `-c FILE` | Preprocessed C context file, repeatable. See below. |
| `--no-data` | Pass only the file that holds the function. |
| `-o FILE` | Write the draft to a file. |

Everything after `--` goes to m2c unchanged:

```sh
uv run --group decomp tools/decomp.py _rpCollTreeDestroy -- --gotos-only
uv run --group decomp tools/decomp.py _rpCollTreeDestroy -- --stack-structs
```

`uv run --group decomp m2c --help` lists what m2c accepts. `uv run --group decomp m2c` also works directly for anything the wrapper does not cover.

## What the draft is good for

- The output is rough. Placeholder structs, guessed field names, missing types, and the occasional broken expression are normal.
- m2c cannot parse C++ context, so it will not know the classes, namespaces, or templates in `src/Game/`. See [Context files](#context-files).
- The draft is for orientation. When it disagrees with the assembly or with objdiff, the assembly is ground truth.

Read it for control flow, call order, stack layout, and the data a function touches. Then write the function with the project's own types and check every change in objdiff.

## Reading the draft

Some shapes in m2c output point at specific original source patterns:

- An expression of the form `-(a * b - c * d)` comes from `fnmsubs`. CodeWarrior emits it for `c * d - a * b`, so write it that way.
- A jump that fits no `if`, loop, or `switch` and looks like a `goto` is often a `return` inside an inlined function. The jump target is the end of the inline expansion.
- Functions that are mostly field assignments, such as constructors and initialization methods, are often quicker to read straight from the `.s` file than from a draft. Each store is one statement, and constants live in the `.obj` blocks of the data sections.
- m2c's own temporaries, casts, and placeholder structs are artifacts of the tool. Replace them with real locals and fields instead of keeping them to force a match.

## From draft to match

Work through the remaining differences in this order:

1. Control flow and the order of calls.
2. The order of loads and stores.
3. Instruction selection.
4. Registers.
5. The stack frame.

The draft helps with the first two. Registers and the frame often fall into place once the first three are right, so leave them for last.

Make one source change at a time, rebuild, and look at the diff before the next change. Even a small edit can move registers and reorder instructions elsewhere in the function.

## Context files

A preprocessed C context file gives m2c types and prototypes, which improves the draft.

`ninja build/<VERSION>/src/path/to/file.ctx` flattens `#include` directives without running a C preprocessor, so directives such as `#ifndef` remain in `.ctx` files. Run a C preprocessor (for example `cpp -P`) on a C context file before passing it to `--context`, or write a small C header with plain `struct` layouts and prototypes for the function at hand.

m2c parses context as C only. It cannot read C++ classes, namespaces, templates, or references, so context files generated from `src/Game/` C++ headers will fail to parse. For C++ functions, run `tools/decomp.py` without `--context` or supply a small C-only header.

m2c caches each parsed context next to it as `*.m2c`. `.gitignore` covers those files.

## Updating m2c

uv installs m2c from its Git repository into `.venv`, and `uv.lock` pins the commit. To move to the newest one:

```sh
uv lock --upgrade-package m2c
uv sync --locked --group decomp
```
