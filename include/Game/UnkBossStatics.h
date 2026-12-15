#ifndef GAME_UNKBOSSSTATICS_H
#define GAME_UNKBOSSSTATICS_H

#include "layout_check.h"

/* Matching workaround: the three boss files reach their first sphere at .bss+0x30.
 * The attack list's node pool accounts for a 0xC-byte destructor record at the start
 * of the section. The object itself leaves a 0x10-byte slot at the end. The linker
 * keeps both because the initialiser addresses the section through its base.
 *
 * The remaining unknown ranges occupy 0x24 bytes before the first sphere and 0x84
 * after the last vector. The arrays preserve their extents and four-byte alignment.
 * Without them the sphere and vector offsets and the section size change. Revisit
 * when the original declarations are known. */
typedef float UnkBossStaticHead[9];
typedef float UnkBossStaticTail[33];
CHECK_SIZEOF(UnkBossStaticHead, 0x24);
CHECK_SIZEOF(UnkBossStaticTail, 0x84);

#endif
