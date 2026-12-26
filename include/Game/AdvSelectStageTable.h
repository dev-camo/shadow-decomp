#ifndef GAME_ADVSELECTSTAGETABLE_H
#define GAME_ADVSELECTSTAGETABLE_H

#include <dolphin/types.h>

/* Stage lookups of the select menus (USA (GUPE8P) 0x802BF244 to 0x802BF494, Japan (GUPJ8P)
 * 0x802BF7D0 to 0x802BFA20, PAL (GUPP8P) 0x802BF7C4 to 0x802BFA14; file, function and parameter
 * names and translation-unit boundary inferred, behaviour from the bodies). In the North American
 * Xbox release these three functions (0x28D950, 0x28D9E0, 0x28DA70) and their tables
 * (0x478E78-0x478F90) sit in the AdvReal menu section between AdvReal::AdvFolder and
 * AdvReal::Option, supporting the split from BlackDoomCtrlUnit_AlterEgo (vtable 0x45503C, first
 * entry 0xEE770). Each returns a stage-table record index (UnkObject_800B74B4) or -1 for an
 * out-of-range index or an empty cell (8 of 30 story cells and 23 of 30 boss cells hold -1).
 * GetFinalStageIndex expects slot in 0..9 (ten slots for nine stages: slots 4 and 5 both select
 * record 0x27, stage 614). The original accepts 10 and reads one word past the table
 * (0x426C6163 when cleared is false in all three releases). Portable builds reject slot 10
 * and skip the save record check for empty cells. With cleared set, each returns -1 unless
 * one of the record's three save parts
 * (UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[record].field_0x4[i]) has
 * field_0x0 set. The select mode moves the first index with left and right and the second with up
 * and down, so they are read as column and row. */
int GetFinalStageIndex(int slot, bool cleared);
int GetRouteBossIndex(int column, int row, bool cleared);
int GetRouteStageIndex(int column, int row, bool cleared);

#endif
