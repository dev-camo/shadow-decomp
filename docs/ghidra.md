# Ghidra

`tools/ghidra_dtk.py` drives Ghidra without the GUI through [PyGhidra](https://github.com/NationalSecurityAgency/ghidra/tree/master/Ghidra/Features/PyGhidra). For each game version (`GUPE8P`, `GUPJ8P`, `GUPP8P`) it keeps a Ghidra project in `ghidra_project/` holding that version's `main.dol` with the names from its `symbols.txt`, and it answers common reverse-engineering questions from the command line: Ghidra's decompilation of a function, cross-references, and string searches.

The same projects open in the Ghidra GUI, so work done in either place is shared.

## Setup

Install the optional `decomp` uv dependency group:

```sh
uv sync --locked --group decomp
```

Because `pyghidra` pins `jpype1<1.8`, which currently ships prebuilt wheels up to Python 3.14, pass `--python 3.14` if `uv` selects Python 3.15 or newer:

```sh
uv sync --locked --group decomp --python 3.14
```

Install [Ghidra](https://github.com/NationalSecurityAgency/ghidra/releases) 12.0 or newer and its JDK, then tell the script where Ghidra lives:

```sh
export GHIDRA_INSTALL_DIR=/path/to/ghidra
```

`--ghidra-dir` does the same per command. If neither is set, the script tries common locations such as `/opt/ghidra`.

Stock Ghidra has no Gekko/Broadway processor, so it cannot disassemble paired-single instructions (`psq_l`, `ps_madd`, and so on). Install the [Ghidra-GameCube-Loader](https://github.com/Cuyler36/Ghidra-GameCube-Loader) extension to get one. The script uses `PowerPC:BE:32:Gekko_Broadway` when it is installed and falls back to `PowerPC:BE:32:default` with a warning when it is not. The fallback is fine for integer code, while functions that use paired singles will have gaps.

Ghidra rejects project paths that contain a directory starting with `.`. Keep `ghidra_project/` (or any custom `--project-dir`) outside dot-prefixed directories.

## Game versions

Each GameCube version has its own DOL and a directory in `config/` with its `symbols.txt` and `splits.txt`. (The PS2 releases are in `config/` too, but the script only reads PowerPC code.) The script keeps the versions apart: version `GUPE8P` lives in `ghidra_project/GUPE8P.gpr`, and every command reads the configuration of the version it works on.

The version is chosen in this order:

1. `-v GAMEID` on the command line. Case does not matter.
2. The `DTK_VERSION` environment variable.
3. The only GameCube version in `config/`, if there is just one.
4. The default version in `configure.py` (`GUPE8P`), with a note on stderr saying which one was picked.

[`tools/decomp.py`](m2c.md) follows the same order.

```sh
uv run --group decomp tools/ghidra_dtk.py import -v GUPE8P
uv run --group decomp tools/ghidra_dtk.py import -v GUPJ8P
uv run --group decomp tools/ghidra_dtk.py strings 'Shadow' -v GUPJ8P
uv run --group decomp tools/ghidra_dtk.py status
```

`status` lists the versions, where each one's binary is, and what has been imported:

```
Ghidra projects: ghidra_project
GUPE8P
  binary   orig/GUPE8P/sys/main.dol
  project  ghidra_project/GUPE8P.gpr
  program  main
GUPJ8P
  binary   orig/GUPJ8P/sys/main.dol
  project  not imported
GUPP8P
  binary   orig/GUPP8P/sys/main.dol
  project  not imported
```

Addresses and names differ between regions, so a name or address taken from one region's output may not match another.

## Importing

Ensure `orig/<VERSION>/sys/main.dol` is present (run the build once if extracting from a disc image), then:

```sh
uv run --group decomp tools/ghidra_dtk.py import
```

This reads the DOL named by `object` in `config/<VERSION>/config.yml` for the chosen version and does the following:

1. Creates one memory block per DOL section, named after the sections in `symbols.txt` (`.init`, `.text`, `.sdata2`, and so on). The bss range from the DOL header is split around the small data sections it overlaps.
2. Sets `r13` and `r2` to the small data bases found in `__init_registers`. The decompiler needs them to resolve `@sda21` accesses to real symbols.
3. Applies `symbols.txt`: function boundaries, names, and data types for the entries marked `data:float`, `data:string`, and the like.
4. Runs Ghidra's auto-analysis and saves the result to `ghidra_project/<VERSION>.gpr`. Pass `--no-analysis` to skip auto-analysis if you only need symbols and on-demand decompilation.

`--binary FILE` imports another file, and `-p NAME` picks its name inside the Ghidra project. ELF files go through Ghidra's own ELF loader and bring their own symbols:

```sh
uv run --group decomp tools/ghidra_dtk.py import --binary build/GUPE8P/main.elf -p main_elf
```

Every other command works on the program called `main` unless `-p` says otherwise.

## Decompiling

```sh
uv run --group decomp tools/ghidra_dtk.py decompile _rpCollTreeDestroy
uv run --group decomp tools/ghidra_dtk.py decompile 0x80440410 RpDMorphAnimationDestroy -o build/draft.c
```

A target is a symbol name or an address. An address inside a function selects that function.

`--unit` decompiles every function of a unit in `splits.txt`. The full path or the file name both work:

```sh
uv run --group decomp tools/ghidra_dtk.py decompile --unit Runtime.PPCEABI.H/global_destructor_chain.c -o build/draft.c
```

Ghidra and [m2c](m2c.md) make different mistakes, so the two drafts are worth reading side by side. m2c stays closer to the instructions, while Ghidra is better at types that flow across functions.

## Cross-references and strings

```sh
uv run --group decomp tools/ghidra_dtk.py xrefs _rpCollTreeDestroy
```

For data, the list shows the reads, writes, and address-of references that Ghidra found. For functions, it also lists the callees.

`strings` takes a case-insensitive regular expression and prints each match with the functions that use it:

```sh
uv run --group decomp tools/ghidra_dtk.py strings 'Shadow'
```

## Keeping names in step with `symbols.txt`

`symbols.txt` stays the source of truth. Two commands move names between it and Ghidra.

After editing `symbols.txt`, or after decomp-toolkit rewrites it:

```sh
uv run --group decomp tools/ghidra_dtk.py sync
```

`sync` applies new and changed names and creates functions that were added. It leaves alone any name that was changed by hand in Ghidra, unless `--force` is given.

After renaming things in the Ghidra GUI:

```sh
uv run --group decomp tools/ghidra_dtk.py renames
uv run --group decomp tools/ghidra_dtk.py renames --apply
```

The first form lists the names that differ. `--apply` writes them into `symbols.txt` and keeps the rest of each line as it was. Check the result with `git diff` before building, because the names have to be valid for the linker.

When `symbols.txt` gives one address several names, the function's name is the main one in Ghidra and the others become extra labels.

## Running your own scripts

`run` executes a Python file with the program already open:

```sh
uv run --group decomp tools/ghidra_dtk.py run my_script.py arg1 arg2
uv run --group decomp tools/ghidra_dtk.py run my_script.py --save
```

The script starts with these names defined:

| Name | Value |
| --- | --- |
| `program`, `currentProgram` | The Ghidra `Program` |
| `flat_api` | A `FlatProgramAPI` for the program |
| `monitor` | A task monitor |
| `project` | The Ghidra `Project` with `--save`, otherwise `None` |
| `session` | The helper's session object. `session.addr(0x80001234)` makes an `Address` |

`ghidra.*` imports work as in any PyGhidra script, and arguments arrive in `sys.argv`. The script runs inside a transaction, so it can change the program. Without `--save` it works on an in-memory copy, and its changes are thrown away.

Addresses at `0x80000000` and above do not fit in a Java `int`, so `flat_api.toAddr(0x80001234)` raises `OverflowError`. Use `session.addr(0x80001234)` or `flat_api.toAddr("0x80001234")`.

## Concurrent access

Every command starts its own Ghidra in its own process, so any number of them can run at once. Ghidra allows one process at a time to hold a project open for writing, and the script works within that rule:

- Commands that only read (`decompile`, `xrefs`, `strings`, `renames`, `status`, and `run` without `--save`) open the project data read-only and never take the lock. They run alongside each other, alongside a writing command, and while the project is open in the GUI.
- Commands that write (`import`, `sync`, and `run --save`) take the project lock. If another process holds it, they print a note and retry until it is free, for up to `--lock-timeout` seconds (600 by default), and then fail.
- A read that starts in the middle of another process's save can fail or see the older state; run it again.

To keep an isolated project directory instead of `ghidra_project/`, set `GHIDRA_DTK_PROJECT_DIR` or pass `--project-dir`:

```sh
export GHIDRA_DTK_PROJECT_DIR=/path/to/ghidra_project
uv run --group decomp tools/ghidra_dtk.py import
```

## Using the GUI

Open `ghidra_project/<VERSION>.gpr` from Ghidra's project window. While it is open there, read-only commands keep working and writing commands wait until the project is closed.

To start over, run `import --overwrite`. That discards everything done to the program in Ghidra, including renames that were not written back with `renames --apply`. Deleting `ghidra_project/` removes all imported programs of all versions.
