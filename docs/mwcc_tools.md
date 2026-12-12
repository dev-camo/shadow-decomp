Native compilers and mwcc-tools
===============================

- [mweppc](https://github.com/doldecomp/mweppc): the GC 2.x compilers decompiled and rebuilt as Linux programs. Downloaded to `build/mweppc` on x86 Linux.
- [mwcc-tools](https://github.com/PrimeDecomp/mwcc-tools): runs some compilers in process, and explains their decisions (the "oracle"). Downloaded to `build/mwcc-tools` on x86-64 Linux, x86-64 Windows and Apple Silicon macOS, the hosts it has releases for.

`configure.py` sets their versions with `config.mweppc_tag` and `config.mwcc_tools_tag`. Set either to `None` to leave that tool out. `ninja tools` downloads both without building anything.

Compilers on Linux
------------------

On Windows the compilers run directly, and on macOS through [wibo](https://github.com/decompals/wibo). On x86 Linux each compile picks the compiler by the `mw_version` of its object:

| `mw_version` | Runs |
| --- | --- |
| `GC/2.0`, `GC/2.5`, `GC/2.6`, `GC/2.7` | The native compiler from mweppc |
| `GC/1.2.5n`, `GC/1.3.2` | The original compiler's code, in process in `mwcc-tools run` |
| Anything else, and every linker | The original `.exe` through wibo |

The objects are the same bytes whichever one runs. Nothing changes in how you build: `uv run --locked ninja`.

The native compilers are 32-bit programs, so the kernel needs 32-bit support (`CONFIG_IA32_EMULATION`), which the common distributions and GitHub's runners have. mwcc-tools downloads the module of a compiler version the first time it compiles with it, into `~/.cache/mwcc-tools`. If the download fails it runs the `.exe` through wibo and prints a warning.

To run every compiler through wibo instead:

```sh
uv run --locked python configure.py --no-native-compilers
```

`--wrapper` does the same, since it names the wrapper to use. To make it the project's default, set `config.native_compilers = False` in `configure.py`.

### How it works

`build.ninja` still names the original compiler in every compile command. Only the wrapper in front of it changes:

```
build/tools/native/wibo build/tools/sjiswrap.exe build/compilers/GC/2.7/mwcceppc.exe ...
```

`build/tools/native/wibo` is a copy of [`tools/native_wrapper.sh`](../tools/native_wrapper.sh). It takes wibo's command line, picks one of the three ways above and falls back to the real wibo at `build/tools/wibo`. It is named `wibo` because mwcc-tools reads each unit's compiler from `build.ninja` and skips a wrapper only if it has that name. This is what lets one configured project build with the native compilers and still work with mwcc-tools.

The native compilers convert UTF-8 sources to Shift JIS themselves, so sjiswrap doesn't run for them.

Using mwcc-tools
----------------

The programs are in `build/mwcc-tools/bin`. Run them from the project root after `uv run --locked python configure.py`:

```sh
# Explain how a function was compiled
build/mwcc-tools/bin/mwcc-tools call oracle.trace project=. unit=main/path/to/file function=MyFunction views.text=true

# Build with the supported compilers and linkers in process, in ninja's place
build/mwcc-tools/bin/mw-ninja
```

Unit names are the ones in `objdiff.json`. `mwcc-tools methods` lists every method, and `build/mwcc-tools/docs` and `build/mwcc-tools/README.md` describe them.

The Python client is in the same download. It finds the `mwcc-tools` beside it:

```sh
PYTHONPATH=build/mwcc-tools/python uv run --locked python my_script.py
```

Things to know:

- The oracle traces `GC/1.3.2`, `GC/2.6` and `GC/2.7`. For those it runs its own build of the compiler, found by the hash of the original `.exe` in `build/compilers`, so it doesn't matter that the build itself used a native compiler. Units of other versions can't be traced.
- mwcc-tools runs the compilers it has no module for through `build/tools/wibo`. The build downloads it on Linux and macOS even when every compile is native.
- `mw-ninja` keeps its own build record in `.n2_db`, separate from ninja's. The first build after switching between `ninja` and `mw-ninja` runs every step again.
- With `--wrapper` or `--compilers` pointing at copies that aren't the original executables, mwcc-tools doesn't recognise them.

To install mwcc-tools for your user instead, so that `mwcc-tools` and `mw-ninja` are on the `PATH` for every project, follow its [README](https://github.com/PrimeDecomp/mwcc-tools#installation). A project can use either copy.
