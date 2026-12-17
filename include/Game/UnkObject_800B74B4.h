#ifndef GAME_UNKOBJECT_800B74B4_H
#define GAME_UNKOBJECT_800B74B4_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The object that fn_800B74B4 returns (placeholder name; the original class is unknown). */
class UnkObject_800B74B4;

/* One of the 0x3B records of 0x50 bytes in the constant table that fn_80176C3C searches (at
 * 0x804C4A18 in the USA release; placeholder name, the original type is unknown). Field types
 * come from the table's initializers and callers; meanings beyond field_0x0, field_0x4 and the
 * documented flag/entry uses are not established. */
struct UnkRecord_80176C3C {
    /* 0x00 */ s32 field_0x0; /* the number fn_80176C3C looks for */
    /* 0x04 */ const char *field_0x4;
    /* TGiPause loads the pause project "CsdFiles/pause/pauseBoss" when the record of
     * lbl_8057D6A0.field_0xA8.field_0x0 has bit 0x10 or bit 0x4 set; TStageInitalizeTask tests
     * bit 0x4 (2-player character selection) and bit 0x8 (calls fn_800B7E44 on player 0). */
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ bool (*field_0xC)();
    /* 0x10 */ bool (*field_0x10)();
    /* 0x14 */ bool (*field_0x14)();
    /* 0x18 */ bool (*field_0x18)();
    /* Three entries of three words, which the pause screen indexes by 0, 1 and 2 (the order of
     * its "dark", "normal" and "hero" nodes). folderPause sets the pattern of an entry's node to 0
     * when the entry's second word is -1 and the entry's icon scene has that node, and draws its
     * message only when the selected entry's second word is not -1. folderStoryRoute takes an
     * entry's first word as the index of a record in this table (meanings unknown; the
     * two-dimensional array is inferred). */
    /* 0x1C */ s32 field_0x1C[3][3];
    /* 0x40 */ s32 field_0x40;
    /* folderPause passes it to fn_80049BC0 as the first number when it is above 0. */
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ s32 field_0x48;
    /* 0x4C */ s32 field_0x4C;
};
CHECK_SIZEOF(UnkRecord_80176C3C, 0x50);

/* The stage callbacks that the records' four callback slots point to, besides those that
 * BASwitch.h, BKTank.h, EscapePlane.h and FrameEffectPool.h declare. The eight fn_8016A* callbacks
 * are defined in fn_8016A9E0.cpp and the twelve fn_80286* callbacks in fn_80286D4C.cpp; the
 * fn_802733* ones are not decompiled yet. Every decompiled callback
 * returns 1, and the four callers (one per slot: USA (GUPE8P) 0x80177E04, 0x80178020 and the
 * Continue and Restart actions) discard the result, so the bool return type is inferred. */
extern "C" {
bool fn_8016A9E0(void);
bool fn_8016AA20(void);
bool fn_8016AA28(void);
bool fn_8016AA30(void);
bool fn_8016AA70(void);
bool fn_8016AA78(void);
bool fn_8016AA80(void);
bool fn_8016AA88(void);
bool fn_802733C4(void);
bool fn_802733E8(void);
bool fn_8027340C(void);
bool fn_80273430(void);
bool fn_80286D4C(void);
bool fn_80286D80(void);
bool fn_80286D88(void);
bool fn_80286D90(void);
bool fn_80286DC4(void);
bool fn_80286DF8(void);
bool fn_80286E00(void);
bool fn_80286E08(void);
bool fn_80286E4C(void);
bool fn_80286E80(void);
bool fn_80286E88(void);
}
bool fn_80286E90();

/* The table of the 0x3B records (placeholder name; 0x804C4A18 in the USA release). */
extern const UnkRecord_80176C3C lbl_804C4A18[0x3B];

/* The names, the parameter types and the const qualifiers are not known (inferred); the behaviour
 * comes from the bodies. */
extern "C" {
/* Returns the object, setting a static pointer to the 4-byte static object (at 0x805EE5F8 in the
 * USA release) on the first call. */
UnkObject_800B74B4 *fn_800B74B4(void);
/* Returns field_0x1C[subIndex][1] of lbl_804C4A18[recordIndex]. The body does not read object
 * or bounds-check either index. */
s32 fn_80176BE4(UnkObject_800B74B4 *object, int recordIndex, int subIndex);
/* Returns the index (0 to 0x3A) of the table's record whose field_0x0 is number, or -1 when there
 * is none. The body does not read object. */
int fn_80176C04(UnkObject_800B74B4 *object, int number);
/* Returns the table's record whose field_0x0 is number, or null when there is none; -1 stands for
 * lbl_8057D6A0.field_0xA8.field_0x0. The body does not read object. */
const UnkRecord_80176C3C *fn_80176C3C(UnkObject_800B74B4 *object, int number);
}

#endif
