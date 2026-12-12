#!/bin/sh

###
# Compiler launcher for Linux. Takes the command line wibo takes and runs the
# compiler without wibo when a replacement for that compiler version is
# installed:
#
#   GC 2.0, 2.5, 2.6, 2.7  native builds from https://github.com/doldecomp/mweppc
#   GC 1.2.5n, 1.3.2       in-process builds from https://github.com/PrimeDecomp/mwcc-tools
#
# Everything else (other compiler versions, the linker, a missing tool) runs
# through wibo as before.
#
# Usage:
#   wibo [sjiswrap.exe] compilers/GC/2.7/mwcceppc.exe ARGS...
#
# The build installs this as build/tools/native/wibo. It has to be named
# "wibo": mwcc-tools reads the compiler of each unit from build.ninja, and
# skips a wrapper only when it is named wibo, wine or sjiswrap. With that name
# build.ninja still names the original mwcceppc.exe, so `mw-ninja` and the
# mwcc-tools oracle work on a project built with the native compilers.
#
# If changes are made, please submit a PR to
# https://github.com/encounter/dtk-template
###

# This script is at $build/tools/native/wibo
build=${0%/*}/../..
wibo=$build/tools/wibo
mweppc=$build/mweppc
mwcc_tools=$build/mwcc-tools/bin/mwcc-tools

# Compiler versions that mwcc-tools runs in process.
# The linkers it also supports are slower than wibo's, so they are left out.
mwcc_tools_versions="1.2.5n 1.3.2"

sjis=0
exe=$1
case ${1##*/} in
sjiswrap | sjiswrap.exe)
    sjis=1
    exe=$2
    ;;
esac

# Only compilers/GC/<version>/mwcceppc.exe has replacements
version=
case $exe in
*/GC/*/mwcceppc.exe)
    version=${exe%/*}
    version=${version##*/}
    ;;
esac

if [ -n "$version" ]; then
    if [ -x "$mweppc/$version/mwcceppc" ]; then
        # MWCC_SJIS=1 converts sources from UTF-8 to Shift JIS, as sjiswrap does
        shift $((sjis + 1))
        MWCC_SJIS=$sjis exec "$mweppc/$version/mwcceppc" "$@"
    fi
    if [ -x "$mwcc_tools" ]; then
        for v in $mwcc_tools_versions; do
            if [ "$v" = "$version" ]; then
                # Converts the sources itself when sjiswrap.exe is in the command
                exec "$mwcc_tools" run "$@"
            fi
        done
    fi
fi

exec "$wibo" "$@"
