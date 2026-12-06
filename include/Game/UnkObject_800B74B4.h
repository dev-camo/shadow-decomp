#ifndef GAME_UNKOBJECT_800B74B4_H
#define GAME_UNKOBJECT_800B74B4_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The object that fn_800B74B4 returns (placeholder name; the original class is unknown). */
class UnkObject_800B74B4;

/* One of the 0x3B records of 0x50 bytes in the constant table that fn_80176C3C searches (at
 * 0x804C4A18 in the USA release; placeholder name, the original type is unknown). Only the words
 * at 0x0, 0x8 and 0x44 and the entries at 0x1C are mapped. */
struct UnkRecord_80176C3C {
    /* 0x00 */ s32 field_0x0; /* the number fn_80176C3C looks for */
    /* 0x04 */ u8 field_0x4[0x8 - 0x4];
    /* TGiPause loads the pause project "CsdFiles/pause/pauseBoss" when the record of
     * lbl_8057D6A0.field_0xA8.field_0x0 has bit 0x10 or bit 0x4 set (meanings unknown). */
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u8 field_0xC[0x1C - 0xC];
    /* Three entries of three words, which the pause screen indexes by 0, 1 and 2 (the order of
     * its "dark", "normal" and "hero" nodes). folderPause sets the pattern of an entry's node to 0
     * when the entry's second word is -1 and the entry's icon scene has that node, and draws its
     * message only when the selected entry's second word is not -1. folderStoryRoute takes an
     * entry's first word as the index of a record in this table (meanings unknown; the
     * two-dimensional array is inferred). */
    /* 0x1C */ s32 field_0x1C[3][3];
    /* 0x40 */ u8 field_0x40[0x44 - 0x40];
    /* folderPause passes it to fn_80049BC0 as the first number when it is above 0. */
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ u8 field_0x48[0x50 - 0x48];
};
CHECK_SIZEOF(UnkRecord_80176C3C, 0x50);

/* The table of the 0x3B records (placeholder name; 0x804C4A18 in the USA release). */
extern const UnkRecord_80176C3C lbl_804C4A18[0x3B];

/* The names, the parameter types and the const qualifiers are not known (inferred); the behaviour
 * comes from the bodies. */
extern "C" {
/* Returns the object, setting a static pointer to the 4-byte static object (at 0x805EE5F8 in the
 * USA release) on the first call. */
UnkObject_800B74B4 *fn_800B74B4(void);
/* Returns the index (0 to 0x3A) of the table's record whose field_0x0 is number, or -1 when there
 * is none. The body does not read object. */
int fn_80176C04(UnkObject_800B74B4 *object, int number);
/* Returns the table's record whose field_0x0 is number, or null when there is none; -1 stands for
 * lbl_8057D6A0.field_0xA8.field_0x0. The body does not read object. */
const UnkRecord_80176C3C *fn_80176C3C(UnkObject_800B74B4 *object, int number);
}

#endif
