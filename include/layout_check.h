#ifndef LAYOUT_CHECK_H
#define LAYOUT_CHECK_H

/* Compile-time checks of structure layout as the original compiler (MWCC) lays it out:
 *
 *     CHECK_SIZEOF(RwRaster, 0x34);
 *     CHECK_OFFSETOF(RwRaster, cType, 0x20);
 *
 * Most layouts are the same on the GameCube and the PS2. Where they differ, each console has its
 * own check, for example CHECK_SIZEOF_GC and CHECK_SIZEOF_PS2, and the offsets in comments are
 * those of the GameCube. A value for the PS2 comes from the PS2 release; without one there, only
 * the GameCube is checked.
 *
 * They emit no code or data. A failed check stops the build with MWCC's "illegal constant
 * expression" error on the struct_layout_check line, so a header edit that moves a member or
 * changes a size is caught in every file that includes it, not only in the files whose objects
 * are compared.
 *
 * Every passing check redeclares the same one-element array, which both C and C++ allow. C++
 * uses a typedef, so checks inside and outside extern "C" blocks do not conflict.
 *
 * The values describe the consoles' ABIs (4-byte pointers, MWCC alignment and enum rules), so the
 * checks are only active under MWCC. Other compilers, for example a host build or an editor, keep
 * compiling the same source with their own layout. */

#if defined(__MWERKS__)
#ifdef __cplusplus
#define LAYOUT_CHECK(condition) typedef char struct_layout_check[(condition) ? 1 : -1]
#else
#define LAYOUT_CHECK(condition) extern char struct_layout_check[(condition) ? 1 : -1]
#endif
#else
#ifdef __cplusplus
#define LAYOUT_CHECK(condition) typedef char struct_layout_check_disabled
#else
#define LAYOUT_CHECK(condition) extern char struct_layout_check_disabled
#endif
#endif

/* The offset of member in type, as an integer constant expression MWCC accepts in C and C++. */
#define LAYOUT_OFFSETOF(type, member) ((unsigned long)&((type *)0)->member)

#define CHECK_SIZEOF(type, size) LAYOUT_CHECK(sizeof(type) == (size))
#define CHECK_OFFSETOF(type, member, offset) LAYOUT_CHECK(LAYOUT_OFFSETOF(type, member) == (offset))

/* The same for one console only. */
#ifdef PLATFORM_PS2
#define CHECK_SIZEOF_GC(type, size) LAYOUT_CHECK(1)
#define CHECK_OFFSETOF_GC(type, member, offset) LAYOUT_CHECK(1)
#define CHECK_SIZEOF_PS2(type, size) CHECK_SIZEOF(type, size)
#define CHECK_OFFSETOF_PS2(type, member, offset) CHECK_OFFSETOF(type, member, offset)
#else
#define CHECK_SIZEOF_GC(type, size) CHECK_SIZEOF(type, size)
#define CHECK_OFFSETOF_GC(type, member, offset) CHECK_OFFSETOF(type, member, offset)
#define CHECK_SIZEOF_PS2(type, size) LAYOUT_CHECK(1)
#define CHECK_OFFSETOF_PS2(type, member, offset) LAYOUT_CHECK(1)
#endif

#endif /* LAYOUT_CHECK_H */
