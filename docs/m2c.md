# m2c

[m2c](https://github.com/matt-kempster/m2c) stands for “Machine code to C”. It started as
`mips_to_c` and can turn both PlayStation 2 MIPS and GameCube PowerPC assembly into a first
C draft. `tools/decomp.py` reads the assembly in `build/<VERSION>/asm/` and chooses the m2c
target for that release.

## Setup

`m2c` is in the optional `decomp` uv dependency group so normal builds and CI do not need it:

```sh
uv sync --locked --group decomp
```

Because `pyghidra` in the same group pins `jpype1<1.8`, which currently ships prebuilt wheels up to Python 3.14, pass `--python 3.14` if `uv` selects Python 3.15 or newer:

```sh
uv sync --locked --group decomp --python 3.14
```

For PS2 builds, pass both `--group ps2` and `--group decomp` to `uv sync` and `uv run`
to keep the splitter and the decompiler installed together.

## When to use it

Use m2c when a function or a whole file has no source yet. Cleaning up the draft with the project's real types, fields, and inline helpers usually gets a function close to matching.

Skip it for a function that is already written and nearly matches. There the objdiff view of the remaining differences tells you more than a new draft.

If a file has no headers, classes, or declarations yet, recover that structure before decompiling function bodies.

## Decompiling a function

Build the [GameCube](../README.md#building) or [PlayStation 2](ps2.md) version first.
Pick a function name from that release's `config/<VERSION>/symbols.txt`. The same C++
function can have different mangled names on the two consoles. If several files define
the same name, pass `--unit` with the function name to select a single definition.
If a PS2 `glabel` has an address suffix of the form `@@XXXXXXXX`, pass the whole label as
written in the assembly.

### PlayStation 2

The PS2 build uses splat. If you only want the assembly, run `ninja split` after
[configuring the release](ps2.md#build-and-verify). These examples read a function,
a whole file and a local function whose name occurs in several files in the USA release.

```sh
uv run --locked --group ps2 --group decomp tools/decomp.py -v SLUS_212.61 NextFloat__15RandomGeneratorFv
uv run --locked --group ps2 --group decomp tools/decomp.py -v SLUS_212.61 --unit Game/Stage/Status/BulletCount
uv run --locked --group ps2 --group decomp tools/decomp.py -v SLUS_212.61 --unit Game/Gadget/Common/Balloon 'GiveItem__FQ25boost21shared_ptr<8CharInfo>Pv'
```

The helper selects `mipsee-mwcc-c++` for Emotion Engine code. The `mwcc` part tells m2c
how to read CodeWarrior names. On its own, `-t mipsee` defaults to GCC. For C, pass
`-t mipsee-mwcc-c`.

The helper prepares a temporary copy of the assembly for m2c. It calls the
static initializer section `.text.init` so m2c reads it as code. For `mipsee` it also
writes registers 8 through 11 as `$a4` through `$a7`. These carry arguments that m2c
can miss if it sees splat's `$t0` through `$t3`.

On a direct tail call (`j` to another function), m2c skips the delay slot. That can
lose an argument or an adjustment to `this`. For `mipsee`, the helper moves the
instruction before the jump and puts `nop` in its place. The build files stay unchanged.

The vector unit programs in `.vutext` use a different instruction set.

### GameCube

The GameCube build uses decomp-toolkit. The helper selects `ppc-mwcc-c++` by default.
For C units such as those in `src/rw/`, pass `-t ppc-mwcc-c`.

```sh
uv run --group decomp tools/decomp.py NextFloat__15RandomGeneratorFv
uv run --group decomp tools/decomp.py -t ppc-mwcc-c _rpCollTreeDestroy
```

### Function and data lookup

The script finds the `.s` file that defines the function and passes it to m2c with `-f`. m2c then prints the function along with declarations and initial values for the globals it uses (`--globals=used`, its default).

The script also adds the files that define the data the function refers to, so m2c can print string literals, float constants, jump tables, and initial values. Without them those show up as `extern` declarations. Pass `--no-data` to leave the extra files out.

Local data stays with its file. For example, `SaveData.cpp` and `AdvSelectStageTable.cpp`
both define `s_routeStages`. On PS2, `GetRouteStage__8SaveDataFii` reads the table in
`SaveData.cpp`. If you need drafts from two files that reuse a local name, run m2c
separately for each file.

For example, try `Init__11SplitScreenFv` on `SLUS_212.61` with and without `--no-data`.
When m2c sees the definition of `g_defaultMipmapK` from `LandManager.s`, it prints
`-7.0f` for the store at offset `0x14`. With `--no-data` it shows the variable name.

Several functions can go in one call, which lets m2c share inferred struct layouts between them:

```sh
uv run --group decomp tools/decomp.py _rpCollTreeDestroy RpDMorphAnimationDestroy -o build/draft.c
```

Mangled C++ names with `<` or `>` in them need quotes:

```sh
uv run --locked --group ps2 --group decomp tools/decomp.py -v SLUS_212.61 'AlignUp<Ui>__FUiUi_Ui'
```

## Decompiling a whole unit

`--unit` takes the path of an assembly file below `build/<VERSION>/asm`, with or without the
extension. Omit the function name to decompile the whole file.

```sh
uv run --group decomp tools/decomp.py --unit rw/plugin/collis/ctdata -o build/file_draft.c
```

Write large drafts to a file under `build/` so they stay out of the repository.

## Options

| Option | Meaning |
| --- | --- |
| `-v GAMEID` | Choose a [supported version](../README.md#supported-versions). Without `-v`, the helper reads `DTK_VERSION` and defaults to `GUPE8P`. |
| `-u NAME` | Decompile a whole assembly file or look up the named functions in that file. |
| `-t TARGET` | Override the target selected for this release. Use `mipsee-mwcc-c` for PS2 C or `ppc-mwcc-c` for GameCube C. |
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
- m2c can infer a class and its `this` pointer from a CodeWarrior name, but it cannot parse C++ headers. See [Context files](#context-files).
- The draft is for orientation. When it disagrees with the assembly or with objdiff, the assembly is ground truth.

Read it for control flow, call order, stack layout, and the data a function touches. Then write the function with the project's own types and check every change in objdiff.

## Reading the draft

Some shapes in m2c output point at specific original source patterns:

- On GameCube an expression of the form `-(a * b - c * d)` comes from `fnmsubs`. CodeWarrior emits it for `c * d - a * b`, so write it that way.
- On PS2, read the instruction in the delay slot of a jump or branch. For example, a
  `jal` can set up the last argument in the following instruction. A branch-likely
  instruction executes its delay slot only when the branch is taken.
- A jump that fits no `if`, loop, or `switch` and looks like a `goto` is often a `return` inside an inlined function. The jump target is the end of the inline expansion.
- Functions that are mostly field assignments, such as constructors and initialization methods, are often quicker to read straight from the `.s` file than from a draft. Look for constants under `.obj` on GameCube and `dlabel` on PS2.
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

On GameCube, `ninja build/<VERSION>/src/path/to/file.ctx` flattens `#include` directives without running a C preprocessor, so directives such as `#ifndef` remain in `.ctx` files. Run a C preprocessor (for example `cpp -P`) on a C context file before passing it to `--context`, or write a small C header with plain `struct` layouts and prototypes for the function at hand.

m2c parses context as C only. It cannot read C++ classes, namespaces, templates, or references, so context files generated from `src/Game/` C++ headers will fail to parse. For C++ functions, run `tools/decomp.py` without `--context` or supply a small C-only header.

m2c caches each parsed context next to it as `*.m2c`. `.gitignore` covers those files.

## Updating m2c

uv installs m2c from its Git repository into `.venv`, and `uv.lock` pins the commit. To move to the newest one:

```sh
uv lock --upgrade-package m2c
uv sync --locked --group decomp
```
