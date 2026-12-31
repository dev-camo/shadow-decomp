/* The constructor of UnkObject_801DDE9C (placeholder name), in a file of its own. USA (GUPE8P), the
 * PS2 release (SLUS-21261, 0x2C9070) and the North American Xbox release (0x53B80) all have it
 * behind CullingGroup's code. In one file with that code Visual C++ would have put it in front: a
 * function that calls nothing comes before those that use the inline accessor of a singleton, as
 * SetupCullingGroups does. The original file name comes between CullingGroup and
 * DeltaMorphAnimManagerTask, because here the files are linked in alphabetical order. */
#include "Game/Common/UnkObject_801DDE9C.h"
#include <cstring>
#include <dolphin/types.h>

/* 0x34 bytes that UnkObject_801DDE9C's constructor clears and whose first two words it sets to -1
 * (placeholder; nothing else in the game reads or writes them, so their layout is not known). */
static s32 lbl_80583860[13];

UnkObject_801DDE9C::UnkObject_801DDE9C() {
    memset(lbl_80583860, 0, sizeof(lbl_80583860));
    lbl_80583860[0] = -1;
    lbl_80583860[1] = -1;
}
