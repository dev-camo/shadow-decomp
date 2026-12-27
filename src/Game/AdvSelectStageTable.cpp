/* Stage lookup tables for the select menus (file, table and function names inferred; see
 * Game/AdvSelectStageTable.h). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/AdvSelectStageTable.h"
#include "Game/UnkObject_800BB74C.h"

/* The stages of the story's six steps, which are the columns of the select menu, with up to five
 * stages each; Stage::None where a column has no stage in that row (name inferred). */
static const Stage::Id s_routeStages[6][5] = {
    {Stage::None, Stage::None, Stage::City1, Stage::None, Stage::None},
    {Stage::None, Stage::Circuit, Stage::Canyon1, Stage::Highway, Stage::None},
    {Stage::None, Stage::HorrorCastle, Stage::PrisonIsland, Stage::Circus, Stage::None},
    {Stage::City2, Stage::ARKPast1, Stage::Canyon2, Stage::EWorld, Stage::Ruins},
    {Stage::ARKRuins1, Stage::Sky, Stage::Jungle, Stage::Space, Stage::ARKPast2},
    {Stage::GunsBase, Stage::DoomsBase1, Stage::EggmansBase, Stage::ARKRuins2, Stage::DoomsBase2},
};

/* The stages with a boss at the same positions, Stage::None where there is none (name inferred). */
static const Stage::Id s_routeBosses[6][5] = {
    {Stage::None, Stage::None, Stage::None, Stage::None, Stage::None},
    {Stage::None, Stage::None, Stage::None, Stage::BossBK1, Stage::None},
    {Stage::None, Stage::BossEggMeka1, Stage::None, Stage::None, Stage::None},
    {Stage::None, Stage::BossGUN1, Stage::None, Stage::BossEggMeka2, Stage::BossBK2},
    {Stage::BossGUN2, Stage::None, Stage::BossEggMeka3, Stage::None, Stage::None},
    {Stage::None, Stage::None, Stage::None, Stage::None, Stage::None},
};

/* The stages of the ten final slots; slots 4 and 5 both have Stage::BossEggmanRobbo_0614 (name
 * inferred, meaning of the order unknown). */
static const Stage::Id s_finalStages[10] = {
    Stage::BossSonic_0611,       Stage::BossBlack_0610,       Stage::BossSonic_0613,
    Stage::BossEggmanRobbo_0612, Stage::BossEggmanRobbo_0614, Stage::BossEggmanRobbo_0614,
    Stage::BossEggmanRobbo_0615, Stage::BossBlack_0616,       Stage::BossSonic_0618,
    Stage::BossBlack_0617};

/* Returns the stage at column and row of the select menu's grid (s_routeStages), or Stage::None
 * when either is out of range. With cleared set, it returns Stage::None unless one of the three
 * parts of the stage's save record has field_0x0 set (behaviour from its body; name inferred). */
Stage::Id GetRouteStage(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return Stage::None;
    }
    if (row < 0 || row >= 5) {
        return Stage::None;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeStages[column][row];
    }
    //! @bug The original uses the empty cell's Stage::None as the index of a save record.
#ifndef SHADOW_MATCHING
    if (s_routeStages[column][row] == Stage::None) {
        return Stage::None;
    }
#endif
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeStages[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeStages[column][row];
        }
    }
    return Stage::None;
}

/* Like GetRouteStage for s_routeBosses (behaviour from its body; name inferred). */
Stage::Id GetRouteBoss(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return Stage::None;
    }
    if (row < 0 || row >= 5) {
        return Stage::None;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeBosses[column][row];
    }
    //! @bug The original reads before the save records on empty cells, starting at (0, 0)
    //! in UpdateGrid.
#ifndef SHADOW_MATCHING
    if (s_routeBosses[column][row] == Stage::None) {
        return Stage::None;
    }
#endif
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeBosses[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeBosses[column][row];
        }
    }
    return Stage::None;
}

/* Returns the stage at index of the final slots (s_finalStages), or Stage::None when index is out
 * of range. With cleared set, it returns Stage::None unless one of the three parts of the stage's
 * save record has field_0x0 set (behaviour from its body; name inferred). */
Stage::Id GetFinalStage(int index, bool cleared) {
    //! @bug The original allows slot 10, one past the end of s_finalStages.
#ifdef SHADOW_MATCHING
    if (index < 0 || index > 10) {
#else
    if (index < 0 || index >= 10) {
#endif
        return Stage::None;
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
    return Stage::None;
}
