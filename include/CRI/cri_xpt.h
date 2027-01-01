#ifndef CRI_CRI_XPT_H
#define CRI_CRI_XPT_H

/* The basic types of CRI's library for sound (ADX) and movies (Sofdec).
 *
 * Where the names in src/CRI come from: the error messages in this game, the symbols in releases of
 * other games (above all an unstripped PS2 binary of Sonic Heroes, which has an older version of
 * the library), and the declarations in other decompilations; see docs/PROVENANCE.md. Names of
 * functions and variables that are inferred are marked. Most names of constants and of members are
 * ours.
 *
 * "PS2" with an address means the PlayStation 2 release of this game (SLUS-21261). It has the same
 * versions of the library, compiled without automatic inlining, so that it still has the functions
 * of a file one by one, in their original order. A file that differs there says so, as sj_mem.c and
 * sj_rbf.c do.
 *
 * "Xbox" with an address means the North American Xbox release. Its compiler expanded short
 * functions as well, but it kept some that the GameCube version does not have. It is the witness
 * for the files of the MPEG decoder that the PlayStation 2 release has in a version of its own.
 *
 * On the GameCube the compiler expanded short functions in their callers, and the linker dropped
 * what nothing calls. Such a function is here only when
 * - another function here calls it,
 * - it has left something behind: its messages, its constants or their order, or a variable that
 *   nothing else sets or that nothing else reads, or
 * - a function that has left something behind calls it, or it only passes its call on to one.
 * Its code follows the PlayStation 2 release.
 */
typedef unsigned char Uint8;
typedef signed char Sint8;
typedef unsigned short Uint16;
typedef signed short Sint16;
#ifdef PLATFORM_PS2
/* long has 64 bits on the PS2. */
typedef unsigned int Uint32;
typedef signed int Sint32;
#else
typedef unsigned long Uint32;
typedef signed long Sint32;
#endif
typedef unsigned long long Uint64;
typedef signed long long Sint64;
typedef float Float32;
typedef double Float64;
typedef char Char8;
typedef Sint32 Bool;

#define TRUE 1
#define FALSE 0

#endif
