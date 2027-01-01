Shadow the Hedgehog  
[![Build Status]][actions] [![Code Progress]][progress] [![Data Progress]][progress]
=============
[<img src="https://decomp.camo.dev/dev-camo/shadow-decomp/svg/overview.svg?w=512&amp;h=256" width="512" height="256">][progress]
=============

[Build Status]: https://github.com/dev-camo/shadow-decomp/actions/workflows/build.yml/badge.svg
[actions]: https://github.com/dev-camo/shadow-decomp/actions/workflows/build.yml
[Code Progress]: https://decomp.camo.dev/dev-camo/shadow-decomp/svg/badges/code.svg
[Data Progress]: https://decomp.camo.dev/dev-camo/shadow-decomp/svg/badges/data.svg
[progress]: https://decomp.camo.dev/dev-camo/shadow-decomp/

A work-in-progress decompilation of Shadow the Hedgehog.

This repository does **not** contain any game assets or assembly whatsoever. An existing copy of the game is required.

Supported versions
==================

**GameCube**

- `GUPE8P`: Rev 0 (USA)
- `GUPJ8P`: Rev 0 (Japan)
- `GUPP8P`: Rev 0 (Europe / Australia)

**[PlayStation 2](docs/ps2.md)**

- `SLUS_212.61` (USA)
- `SLPM_661.66` (Japan)
- `SLES_535.42` (Europe)
- `SLKA_253.35` (Korea)

AI Use Disclosure
========================

This project uses large language model (LLM) assistance tools to support
decompilation analysis, code development, build troubleshooting, and documentation.

Dependencies
============

Install [uv](https://docs.astral.sh/uv/getting-started/installation/), then run
these commands from the repository root:

```sh
uv sync --locked
```

The project requires Python 3.14 or newer. uv creates `.venv` and installs the
Ninja version recorded in `uv.lock`, obtaining a compatible Python if needed.
Use `uv run --locked` for project commands; activating the environment is optional.
Keep `pyproject.toml` and `uv.lock` together when setting up another checkout.
If `--locked` reports an inconsistent lockfile, resolve the manifest/lockfile mismatch
instead of bypassing the check or upgrading dependencies as part of a normal build.

The GameCube build downloads its pinned decomp-toolkit, objdiff CLI, compiler package,
and other native tools into `build/`. These are separate from uv's Python
environment. On x86 Linux, the compilers run as native Linux programs or in process
(see [docs/mwcc_tools.md](docs/mwcc_tools.md)), and the linker and any other Windows tools
run through wibo; on macOS, everything runs through wibo; on Windows, use native tooling. Cross-host filesystem watching can affect objdiff
automatic rebuilds, so rebuild explicitly if changes are not detected.

Building
========

For PlayStation 2, follow the [PS2 instructions](docs/ps2.md).
The steps below build the GameCube versions.

- Clone the repository:

  ```sh
  git clone https://github.com/dev-camo/shadow-decomp.git
  ```

- Copy your game's disc image to `orig/{GUPE8P,GUPJ8P,GUPP8P}`.
  - Supported formats: ISO (GCM), RVZ, WIA, WBFS, CISO, NFS, GCZ, TGC
  - After the initial build, the disc image can be deleted to save space.

- Configure:

  ```sh
  uv run --locked python configure.py
  ```

  To use another region, run `uv run --locked python configure.py --version GUPJ8P`
  or `uv run --locked python configure.py --version GUPP8P` before building.
  Running `uv run --locked python configure.py` selects the default `GUPE8P` (USA).

- Build:

  ```sh
  uv run --locked ninja
  ```

Diffing
=======

Once the initial build succeeds, an `objdiff.json` should exist in the project root.

If launching objdiff outside the uv environment on Linux/macOS, configure with
`uv run --locked python configure.py --ninja .venv/bin/ninja` so automatic rebuilds
use the project's Ninja. Include `--version GUPJ8P` or `--version GUPP8P` when
working on those regions. On Windows, use `.venv/Scripts/ninja.exe` for this option.

Download the latest release from [encounter/objdiff](https://github.com/encounter/objdiff). Under project settings, set `Project directory`. The configuration should be loaded automatically.

Select an object from the left sidebar to begin diffing. Changes to the project will rebuild automatically: changes to source files, headers, `configure.py`, `splits.txt` or `symbols.txt`.

![](.github/assets/objdiff.png)

Decompilation helpers
=====================

Optional helper scripts for [m2c](https://github.com/matt-kempster/m2c) (`tools/decomp.py`) and [PyGhidra](https://github.com/NationalSecurityAgency/ghidra/tree/master/Ghidra/Features/PyGhidra) (`tools/ghidra_dtk.py`) live in the `decomp` uv dependency group (`uv sync --locked --group decomp`).

- [m2c helper](docs/m2c.md): generate rough C drafts from GameCube or PS2 assembly in `build/<VERSION>/asm`
- [Ghidra helper](docs/ghidra.md): headless DOL import, decompilation, cross-references, string search, and `symbols.txt` sync

Attribution
===========

This decompilation builds on work published by other decompilation and reverse-engineering
projects, among them [Resident Evil 4](https://github.com/adonis-singh/re4) (CRI middleware and Dolphin SDK),
the [Dolphin SDK 2004 decompilation](https://github.com/doldecomp/dolsdk2004),
[Twilight Princess](https://github.com/zeldaret/tp) (CodeWarrior runtime) and
[Heavy Iron DWARF Dumps](https://github.com/seilc/hidwarfs) (RenderWare names). The headers in `include/boost/`
are adapted from [Boost 1.32](https://www.boost.org/) under the
[Boost Software License 1.0](include/boost/LICENSE_1_0.txt).

[docs/PROVENANCE.md](docs/PROVENANCE.md) lists every project and what it was used for.
