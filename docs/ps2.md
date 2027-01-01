# PlayStation 2 builds

Run these commands in the repository root with [uv](https://docs.astral.sh/uv/getting-started/installation/).
Extract the executable from your own disc and put it at the path for your release. Both European
discs contain the same executable and share one progress history.

| Release | Version and progress | Input file |
| --- | --- | --- |
| USA | [`SLUS_212.61`](https://decomp.camo.dev/dev-camo/shadow-decomp/?version=SLUS_212.61) | `orig/SLUS_212.61/SLUS_212.61` |
| Japan | [`SLPM_661.66`](https://decomp.camo.dev/dev-camo/shadow-decomp/?version=SLPM_661.66) | `orig/SLPM_661.66/SLPM_661.66` |
| Europe | [`SLES_535.42`](https://decomp.camo.dev/dev-camo/shadow-decomp/?version=SLES_535.42) | `orig/SLES_535.42/SLES_535.42` |
| Korea | [`SLKA_253.35`](https://decomp.camo.dev/dev-camo/shadow-decomp/?version=SLKA_253.35) | `orig/SLKA_253.35/SLKA_253.35` |

## Build and verify

Substitute the version from the table for `SLUS_212.61` to build another release.

```sh
uv sync --locked --group ps2
uv run --locked --group ps2 python configure.py -v SLUS_212.61
uv run --locked --group ps2 ninja -j4
```

The first build downloads CodeWarrior for PlayStation 2 3.0.1 build 151, the assembler and
the comparison tools. Prebuilt assemblers are available for Linux x86-64, Windows x86-64
and macOS arm64. On other hosts, pass `--binutils` with the directory containing
`mips-ps2-decompals-as`.

To use a local compiler and linker, pass `--compilers` with the directory containing
`mwccps2.exe` and `mwldps2.exe`. On Linux and macOS these run through wibo by default.
Use `--wrapper` to select a different wrapper.

Changing the size of the environment or the length of the command line can change
the code that CodeWarrior generates. With `wibo`, Ninja sets the compiler's search
path to its own directory, clears the other environment variables and passes the
flags in a response file. The compiler sees `mwccps2.exe` as its program name
regardless of the installation path.

The `--dtk` and `--objdiff` options accept either an executable or a source tree to build
with Cargo.

The build checks the input hash before splat disassembles the executable. GNU as assembles each
unit into an object under `build/<version>/obj/`. These objects are the reference for objdiff.
The build compiles every source file named under `Game/` in the release's `splits.txt` for
comparison. The linker takes a compiled object from `build/<version>/src/` for each completed
unit and the reference object for every remaining unit. The order in `build/<version>/objects.txt`
matters because several files can define the same inline function.

The linker always writes `build/<version>/main.elf.xMAP` for the coverage check.
`ninja diff` checks global symbol addresses and compares the linked program with the original.
It also verifies the SHA-1 of the entire stripped file, including the headers and padding.
The default build checks the report as well. A successful link alone says nothing about how
many functions have been recovered.

## Read a function

After configuring, `ninja split` writes the assembly to `build/<version>/asm/`. This target
needs the assembler and splat. It skips the compiler, linker and report. Use the
[m2c helper](m2c.md#playstation-2) to get a C draft from that assembly.

```sh
uv run --locked --group ps2 ninja -j4 split
uv run --locked --group ps2 --group decomp tools/decomp.py -v SLUS_212.61 NextFloat__15RandomGeneratorFv
```

## Inspect compiler commands

After the split, Ninja can list the PS2 compilation commands for the selected release.
For example, to save the USA commands in the build directory, run

```sh
uv run --locked --group ps2 ninja -t compdb -x cc > build/SLUS_212.61/compile_commands.json
```

The `-x` option expands response files so you can inspect the flags. Use Ninja to
reproduce a build, since running an expanded command can give different code.
The GameCube build writes a separate Clang compilation database at the repository root.

## Compare changes

After the first build, open the repository in objdiff. Run configure again to change releases.
Each release keeps its own files under `build/<version>/`. The repository has one active
`build.ninja` and `objdiff.json` at a time. Running configure without a version selects the
USA GameCube release (`GUPE8P`).

Save a baseline on a verified build. After editing source, compare the current objects with it.

```sh
uv run --locked --group ps2 ninja -j4 baseline
# Edit the source.
uv run --locked --group ps2 ninja -j4 changes_all
uv run --locked --group ps2 ninja -j4 progress
```

`changes` and `changes_all` work while the executable differs. They use
`report_unverified.json` for the current objects. Only an explicit `baseline` updates
`baseline.json`. The default build and `progress` require a verified `report.json`.
If a compiled object loses a function, objdiff can still count it as matched in a completed
unit. In that case `changes_all` can show no difference. Run `progress` to check the function
against the link map and the compiled symbols.

## What the report counts

The split covers the load segment once, including zero-filled memory. Code totals count the
sizes of functions in `.text` and the static initializers in `.init`. Alignment between them
earns no code credit. The vector unit microcode in `.vutext` is compared as data.

- **Linked** counts the contributions of the compiled units. The build checks their input
  paths and the linker map, including which file supplied each retained inline function.
  Each retained function needs a counterpart of the same size in the compiled object.
- **Matched** counts functions and data sections that score 100% in objdiff. A compiled file
  can earn matches while the linker still uses the split object. Both full and partial scores
  need a compiled counterpart. In a file still linked from the split, a function of a
  different size can earn a partial score.
- A unit with no compiled object contributes to the totals and earns no match or link credit.
- The progress categories are those of the GameCube builds. `configure.py` gives a file the
  same category on both consoles. Code that `splits.txt` does not assign to a file counts
  only in the totals, and a library's category appears with its first file.

The build pairs compiler-generated locals in `objdiff.json`. It ignores spaces at the end of
initializer names and the number in names such as `__arraydtor$992` if each object has a
single local of that name and type.

A 100% function score can hide a different call target. For example, in the USA release
(`SLUS_212.61`), the call at `0x659490` in `Vibration::ManagerUnit::Impl` goes to the
`ServerPS2` constructor at `0x65B650`. Before we selected the server by console, objdiff gave
the caller 100% even though its relocation named the `ServerGC` constructor. Check the
relocations before linking a file from source.

A data section can score below 100% even when the linked bytes match. For example,
CodeWarrior emits separate `.rodata` sections for the tables in `NpcAmySound.cpp`. The linker
aligns them. The split object has one `.rodata` section that already includes that padding.

Pull requests from branches in this repository run the checks. On pushes to `main`, each
successful release publishes its verified report under the version ID in the table. The
[PS2 workflow](https://github.com/dev-camo/shadow-decomp/actions/workflows/ps2.yml) also saves
the report and the linker map as separate artifacts.

## Try another source file

1. Save a baseline. Find the file's ranges in `config/<version>/splits.txt` and the names
   at those addresses in `symbols.txt`.
2. Run `ninja -j4 objdiff.json` to compile and pair the objects. Inspect the differences
   in objdiff or with `ninja changes_all`. Named game files absent from the object list
   in `tools/ps2/project.py` use the default flags and keep the split object in the link.
3. To try the compiled object in the link, change its entry from `NonMatching` to `Matching`.
   If the file has no entry, add one like `Object(Matching, "Game/Math/RandomGenerator.cpp")`.
   To test other compiler flags without changing the link, use `NonMatching` and set `cflags`.
4. Run `ninja -j4 progress` to test the link, symbol addresses, file contents and report.
   Even if all functions match, check the data and the order of static initializers.
   Repeat for each affected release. Keep extracted files under `orig/` and `build/` out of Git.
