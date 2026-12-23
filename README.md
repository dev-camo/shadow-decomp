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

Supported versions:

- `GUPE8P`: Rev 0 (USA)
- `GUPJ8P`: Rev 0 (Japan)
- `GUPP8P`: Rev 0 (Europe / Australia)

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

The build downloads its pinned decomp-toolkit, objdiff CLI, compiler package,
and other native tools into `build/`. These are separate from uv's Python
environment. On x86 Linux, the compilers run as native Linux programs or in process
(see [docs/mwcc_tools.md](docs/mwcc_tools.md)), and the linker and any other Windows tools
run through wibo; on macOS, everything runs through wibo; on Windows, use native tooling. Cross-host filesystem watching can affect objdiff
automatic rebuilds, so rebuild explicitly if changes are not detected.

Building
========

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

- [m2c helper](docs/m2c.md): generate rough C drafts from `build/<VERSION>/asm`
- [Ghidra helper](docs/ghidra.md): headless DOL import, decompilation, cross-references, string search, and `symbols.txt` sync

Attribution
===========

This decompilation builds on work published by other decompilation and reverse-engineering
projects. Their sources were used as references for the code, names and layouts listed
below; every reconstructed file is still verified against this game's own executable.

| Project | Used for |
| --- | --- |
| [Resident Evil 4](https://github.com/adonis-singh/re4) (GameCube) | CRI middleware sources used as the basis for most of `src/CRI/`: ADX (ADXF, ADXB format decoders, ADXSJD, ADXT init, header decoding, ADXPD, ADXRNA, ADXAMP, errors), LSC, SJ, SVM, CVFS and the MFCI/GCCI device interfaces, Sofdec MPV/MPS/SFD and UTY helper units and the MWSTM stream glue, including the four named conversion messages in `mwsfdsfx.c`; the CRI interface and Sofdec layout headers; the Dolphin SDK headers (`include/dolphin`, `include/libc`) and SDK sources in `src/dolphin/`; names for CRI and Dolphin SDK functions |
| [Dolphin SDK 2004 decompilation](https://github.com/doldecomp/dolsdk2004) | Origin of the Dolphin SDK sources and headers (taken via the Resident Evil 4 project) behind `src/dolphin/`, `include/dolphin` and `include/libc`, including the `SDK_REVISION` handling of the Nov 2004 GX/OS builds; also used directly for `CARDOpen.c`, `CARDNet.c`, `__start.c`, `__ppc_eabi_init.c`, `dsp_debug.c` and `odenotstub.c` in `src/dolphin/` |
| [Mario Party 4 PC port (partyboard)](https://github.com/mariopartyrd/partyboard) | OdemuExi2 `DebuggerDriver.c` source used for `src/dolphin/DebuggerDriver.c` (taken via the Resident Evil 4 project) |
| [The Legend of Zelda: Twilight Princess](https://github.com/zeldaret/tp) | CodeWarrior runtime and MSL C sources and headers (`src/PowerPC_EABI_Support/`): fdlibm math, mem, mem_funcs, direct_io, signal, string, strtoul, strtold, wchar_io, arith, buffer_io, char_io, ctype, extras (file layout), file_io, FILE_POS, critical_regions, errno, ansi_files, uart_console_io_gcn, __va_arg, ptmf and NMWException, and the GC/2.7 runtime build flags; the MSL alloc.c pool structures and `__pool_free`, and the Gecko_ExceptionPPC fragment registration, used by `src/Runtime.PPCEABI.H/` |
| [Mortal Kombat: Deception](https://github.com/ShulkMaster/mk-deception) (GameCube) | CRI svm.c, lsc.c and adx_fini.c references: function order and names such as `SVM_ExecSvrMain`/`Fs`/`Vsync`/`MwIdle`, `SVM_SetCbBdr`, `LSC_SetLpFlg` and `LSC_Start`; the inlined cosine helper `dctac_Cos` in CRI dct_ac.c. The Sofdec `sfset_SetCondAll` helper groups the handle loop and library default update in CRI sfd_set.c. The CVFS code in `cri_cvfs.c` shows the device lookup and optional prefix. The timestamp queue in `sfd_pts.c` separates the packet search from the read-index update and uses a shared wrap macro |
| [Sonic Adventure 2](https://github.com/reshaped/sonic-adventure-2) | The event module's symbol table confirms the Sofdec helper name `sfset_SetCondAll`. The ADX decoder also provides a reference for `ADXB_EndDecode` and its block and padding calculations. The Sofdec header reader in `sfd_hds.c` illustrates the byte cursor and the two packet header lengths used by `SFHDS_SetHdr`. Its event symbols name `sfmps_SkipZeroPack` and `sfmps_SetMpsRaw`. The latter groups the saved video and audio system headers in `sfd_mps.c` |
| [Street Fighter III: 3rd Strike](https://github.com/crowded-street/3s-decomp) | Newer CRI lsc.c reference: source order, error-code numbering and names such as `LSC_ResetEntry` and the LSC stream queries; CRI adx_fs.c function bodies and ADXF/ADXSTM function names; CRI adx_lsc.c function names, order and error codes; CRI adx_tlk2.c (`ADXT_StartFname`, `ADXT_StartAfs`) and ADXT names such as `ADXT_StopWithoutLsc` and `ADXT_GetTimeReal`. The Pro Logic II loop precedes `ADXB_EndDecode` in CRI adx_bsc.c. The server in `adx_tsvr.c` separates the preparation and playback states |
| [Teenage Mutant Ninja Turtles 2: Battle Nexus](https://github.com/xntrz/tmnt2) (PC reimplementation) | CRI adx_fs.c structure: public `ADXF_*` entries wrapping `adxf_*` workers, and names such as `adxf_OpenRange` |
| [The World Ends With You](https://github.com/Yotona/twewy) | CRI adx_crs.c function order and the names `ADXCRS_Enter` and `ADXCRS_Leave`; CRI adx_stmc.c structure (public `ADXSTM_*` entries over `adxstm_*` workers). The ADX decoder uses the `ADXB_EndDecode` helper after a block finishes. The CVFS code in `cri_cvfs.c` shows the device lookup and optional prefix |
| [Dragon Ball Z: Budokai Tenkaichi 3](https://github.com/z3xox/Tenkaichi3Decomp) | CRI adx_fs.c worker and wrapper naming notes |
| [Xenoblade Chronicles](https://github.com/xbret/xenoblade) | CRI sj_crs.c names `SJCRS_Init` and `SJCRS_Finish` |
| [Sonic Heroes](https://github.com/Jovinull/sonicheroes) | CRI cri_cvfs.c and adx_fini.c comparison references. ADXT preparation and playback state handlers in `adx_tsvr.c` |
| [BlueBlur](https://github.com/blueskythlikesclouds/BlueBlur) (Sonic Generations), [SWA](https://github.com/hedge-dev/SWA) (Sonic Unleashed), [Marathon Recompiled](https://github.com/sonicnext-dev/MarathonRecomp) and [Marathon Library](https://github.com/ReimousTH/Sonic-The-Hedgehog-2006-Marathon-Library) (Sonic the Hedgehog, 2006), [OpenLW](https://github.com/Radfordhound/OpenLW) (list of file names) | Names only, for the CSD interface library in `Game/CSD`: the classes `SubjectBase`, `CObserverBase`, `CSceneObserver`, `CNodeObserver`, `CSceneMotionRepeat`, `CMotionPattern`, `CMotionPalette` and `CFontCollection`, the data types `Scene`, `Node` and `MotionPattern`, and the original names of the library's files |
| [The Legend of Zelda: The Wind Waker](https://github.com/zeldaret/tww) and [Twilight Princess](https://github.com/zeldaret/tp) | Metrowerks runtime and Dolphin OS references for GCN_mem_alloc.c, abort, signal and heap function names; the CPlusLibPPC.cp runtime file layout (Wind Waker) |
| [Pikmin 2](https://github.com/projectPiki/pikmin2) | Metrowerks MSL allocator references (alloc.c function names and sizes); the MSL `__strtold` body used for strtold.c, the ansi_fp.c, printf.c, scanf.c and mbstring.c functions, the MetroTRK sources and headers, and the float.c and locale.c data; original sizes of the dead-stripped MSL string.c functions |
| [Super Mario Strikers](https://github.com/yannicksuter/smstrikers-decomp) | Reference for the MSL tree's shared node operations and key-parameterized lookup in `<map>` |
| [Metroid Prime](https://github.com/PrimeDecomp/prime) and [Mario Kart: Double Dash!!](https://github.com/doldecomp/mkdd) | Metrowerks MSL allocator comparison references |
| [Sun fdlibm](https://www.netlib.org/fdlibm/k_tan.c) | Double-precision tangent kernel in MSL C (`k_tan.c`), adapted for the original tiny-argument reciprocal and constant layout |
| [fdlibm](https://www.netlib.org/fdlibm/) via [newlib](https://github.com/mirror/newlib-cygwin/blob/master/newlib/libm/math/ef_acos.c) | The single precision acos (`ef_acos.c`, float conversion by Ian Lance Taylor, Cygnus Support) adapted for the keyframe interpolation in `src/rw/fn_80445CF4.c`; its notices are kept with the code |
| [Boost 1.32](https://www.boost.org/) (Boost Software License 1.0) | The headers in `include/boost/` (`config` (exception configuration), `assert`, `checked_delete`, `scoped_ptr`, `scoped_array`, `shared_ptr` with its `shared_count`, `weak_ptr`, `enable_shared_from_this`, `throw_exception`, `get_pointer`, `mem_fn`, `bind`, `visit_each`, `function`, `utility/addressof`) are adapted from the Boost 1.32 sources and checked against the game's code; each file keeps its Boost copyright notice and `include/boost/LICENSE_1_0.txt` is the license text |
| [Heavy Iron DWARF Dumps](https://github.com/seilc/hidwarfs) (the Ratatouille GameCube prototype of January 18, 2006) | Original names, parameters and types of RenderWare functions that the compiler expanded in this game, reconstructed from the prototype's debug data |
| [decomp-toolkit](https://github.com/encounter/decomp-toolkit), [dtk-template](https://github.com/encounter/dtk-template) and [objdiff](https://github.com/encounter/objdiff) | Project tooling, build template and object diffing |
