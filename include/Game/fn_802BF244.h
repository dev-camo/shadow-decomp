#ifndef GAME_FN_802BF244_H
#define GAME_FN_802BF244_H

#include "dolphin/types.h"

/* Stage lookups of the select menus (USA (GUPE8P) 0x802BF244 to 0x802BF494; names and parameter
 * names inferred, behaviour from the bodies). Each returns the index of a record of the stage table
 * (UnkObject_800B74B4) or -1 for an index out of range. With cleared set, it returns -1 unless one
 * of the record's three save parts
 * (UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[record].field_0x4[i]) has
 * field_0x0 set. The select mode moves the first index with left and right and the second with up
 * and down, so they are read as column and row. */
s32 fn_802BF244(s32 slot, bool cleared);
s32 fn_802BF2EC(s32 column, s32 row, bool cleared);
s32 fn_802BF3C0(s32 column, s32 row, bool cleared);

#endif
