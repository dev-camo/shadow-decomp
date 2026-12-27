#ifndef GAME_ADVSELECTSTAGETABLE_H
#define GAME_ADVSELECTSTAGETABLE_H

#include "Game/StageId.h"
#include <dolphin/types.h>

/* Stage lookups of the select menus (USA (GUPE8P) 0x802BF244 to 0x802BF494, Japan (GUPJ8P)
 * 0x802BF7D0 to 0x802BFA20, PAL (GUPP8P) 0x802BF7C4 to 0x802BFA14; file, function and parameter
 * names and translation-unit boundary inferred, behaviour from the bodies). In the North American
 * Xbox release these three functions (0x28D950, 0x28D9E0, 0x28DA70) and their tables
 * (0x478E78-0x478F90) sit in the AdvReal menu section between AdvReal::AdvFolder and
 * AdvReal::Option, supporting the split from BlackDoomCtrlUnit_AlterEgo (vtable 0x45503C, first
 * entry 0xEE770). Each returns a stage, or Stage::None for an out-of-range index or an empty cell
 * (8 of 30 story cells and 23 of 30 boss cells are empty). GetFinalStage expects slot in 0..9 (ten
 * slots for nine stages: slots 4 and 5 both select Stage::BossEggmanRobbo_0614). The original
 * accepts 10 and reads one word past the table (0x426C6163 when cleared is false in all three
 * releases). Portable builds reject slot 10 and skip the save record check for empty cells. With
 * cleared set, each returns Stage::None unless one of the three parts of the stage's save record
 * (UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x78[stage].field_0x4[i]) has
 * field_0x0 set. The results are the enumeration in the original too: in the PS2 release
 * (SLUS-21261) UpdateGrid narrows them to a byte (0x5A78E4, 0x5A7A9C and 0x5A7B6C), and the tables
 * have bytes (0x84DF40). The select mode moves the first index with left and right and the second
 * with up and down, so they are read as column and row. */
Stage::Id GetFinalStage(int slot, bool cleared);
Stage::Id GetRouteBoss(int column, int row, bool cleared);
Stage::Id GetRouteStage(int column, int row, bool cleared);

#endif
