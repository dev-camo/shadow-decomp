/* Stage lookup tables for the select menus (file, table and function names inferred; see
 * Game/AdvSelectStageTable.h). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvSelectStageTable.h"
#include "Game/UnkObject_800BB74C.h"

/* The stage record numbers of the story's six steps, which are the columns of the select menu,
 * with up to five stages each; -1 where a column has no stage in that row (name inferred). */
static const s32 s_routeStages[6][5] = {
    {-1, -1, 0x05, -1, -1},         {-1, 0x06, 0x07, 0x08, -1},     {-1, 0x09, 0x0A, 0x0B, -1},
    {0x0C, 0x0D, 0x0E, 0x0F, 0x10}, {0x11, 0x12, 0x13, 0x14, 0x15}, {0x16, 0x17, 0x18, 0x19, 0x1A},
};

/* The record numbers of the boss stages at the same positions, -1 where there is none (name
 * inferred). */
static const s32 s_routeBosses[6][5] = {
    {-1, -1, -1, -1, -1},       {-1, -1, -1, 0x1C, -1},   {-1, 0x1D, -1, -1, -1},
    {-1, 0x1E, -1, 0x1F, 0x20}, {0x21, -1, 0x22, -1, -1}, {-1, -1, -1, -1, -1},
};

/* The stage record numbers of the ten final slots for nine stages (slots 4 and 5 both select
 * record 0x27, stage 614; meaning of the order unknown). */
static const s32 s_finalStages[10] = {0x24, 0x23, 0x26, 0x25, 0x27, 0x27, 0x28, 0x29, 0x2B, 0x2A};

/* Returns the record number at column and row of the select menu's grid (s_routeStages), or -1
 * when either is out of range. With cleared set, it returns -1 unless one of the record's three
 * parts has field_0x0 set (behaviour from its body; name inferred). */
int GetRouteStageIndex(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeStages[column][row];
    }
    //! @bug The original uses the empty cell's -1 as a save record index.
#ifndef SHADOW_MATCHING
    if (s_routeStages[column][row] == -1) {
        return -1;
    }
#endif
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeStages[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeStages[column][row];
        }
    }
    return -1;
}

/* Like GetRouteStageIndex for s_routeBosses (behaviour from its body; name inferred). */
int GetRouteBossIndex(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeBosses[column][row];
    }
    //! @bug The original reads before the save records on empty cells, starting at (0, 0)
    //! in UpdateGrid.
#ifndef SHADOW_MATCHING
    if (s_routeBosses[column][row] == -1) {
        return -1;
    }
#endif
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeBosses[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeBosses[column][row];
        }
    }
    return -1;
}

/* Returns the record number of final stage index, or -1 when index is out of range. With cleared
 * set, it returns -1 unless one of the record's three parts has field_0x0 set (behaviour from
 * its body; name inferred). */
int GetFinalStageIndex(int index, bool cleared) {
    //! @bug The original allows slot 10, one past the end of s_finalStages.
#ifdef SHADOW_MATCHING
    if (index < 0 || index > 10) {
#else
    if (index < 0 || index >= 10) {
#endif
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_finalStages[index];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_finalStages[index]].field_0x4[i].field_0x0 !=
            0) {
            return s_finalStages[index];
        }
    }
    return -1;
}
