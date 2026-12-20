/* Stage-selection lookup tables for AdvRealSelectMode (original file name and function names
 * unknown; table names inferred from AdvRealSelectMode's story, expert and boss selectors;
 * definitions in reverse address order). */
#include "Game/fn_802BF244.h"
#include "Game/UnkObject_800BB74C.h"

/* Story-stage indices (5..26, -1 for empty grid cells), returned by fn_802BF3C0. */
static const s32 s_storyStages[6][5] = {
    {-1, -1, 5, -1, -1},  {-1, 6, 7, 8, -1},    {-1, 9, 10, 11, -1},
    {12, 13, 14, 15, 16}, {17, 18, 19, 20, 21}, {22, 23, 24, 25, 26},
};

/* Expert-stage indices (28..34, -1 for empty grid cells), returned by fn_802BF2EC. */
static const s32 s_expertStages[6][5] = {
    {-1, -1, -1, -1, -1}, {-1, -1, -1, 28, -1}, {-1, 29, -1, -1, -1},
    {-1, 30, -1, 31, 32}, {33, -1, 34, -1, -1}, {-1, -1, -1, -1, -1},
};

/* Boss-stage indices (35..43, 10 slots), returned by fn_802BF244. */
static const s32 s_bossStages[10] = {
    36, 35, 38, 37, 39, 39, 40, 41, 43, 42,
};

s32 fn_802BF3C0(s32 column, s32 row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = fn_800BB74C();
    if (!cleared) {
        return s_storyStages[column][row];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_storyStages[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_storyStages[column][row];
        }
    }
    return -1;
}

s32 fn_802BF2EC(s32 column, s32 row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = fn_800BB74C();
    if (!cleared) {
        return s_expertStages[column][row];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_expertStages[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_expertStages[column][row];
        }
    }
    return -1;
}

/* @bug Original checks slot > 10 against the 10-entry s_bossStages table (off-by-one when
 * slot == 10); portable builds reject slot >= 10. */
s32 fn_802BF244(s32 slot, bool cleared) {
#ifdef SHADOW_MATCHING
    /* Matching workaround: keep the original slot > 10 bound check in matching builds. */
    if (slot < 0 || slot > 10) {
        return -1;
    }
#else
    if (slot < 0 || slot >= 10) {
        return -1;
    }
#endif
    UnkObject_800BB74C *save = fn_800BB74C();
    if (!cleared) {
        return s_bossStages[slot];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_bossStages[slot]].field_0x4[i].field_0x0 != 0) {
            return s_bossStages[slot];
        }
    }
    return -1;
}
