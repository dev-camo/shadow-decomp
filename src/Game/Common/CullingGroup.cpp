/* The table of the culling groups and the function that installs it in the CharaColliManager. File
 * name inferred from its contents. The table ends 4 bytes before an 8-byte boundary in .rodata, and
 * the class name string of DeltaMorphAnimManagerTask.cpp starts at that boundary instead of
 * right after the table, as the .rodata of a new file does; so the table and this function are a
 * file of their own. */
#include "Game/Common/CullingGroup.h"
#include "Game/System/BitTable.h"
#include "Game/Collision/CharaColliManager.h"

/* Which groups meet: row x has a 1 in column y when group x is tested against group y. The table is
 * symmetric but for one pair: GROUND_SEARCH is tested against 9, but not 9 against
 * GROUND_SEARCH. */
static const u8 s_cullingGroupTable[CULLING_GROUP_COUNT][CULLING_GROUP_COUNT] = {
    {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    {1, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0},
    {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 1, 0},
    {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0},
    {1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 0, 0, 0, 1, 0, 1, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 1, 1, 0, 1, 0, 0},
    {1, 1, 1, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 1, 0, 1, 0, 0},
    {1, 1, 1, 1, 0, 1, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 0},
    {1, 1, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0},
    {1, 1, 1, 1, 0, 0, 1, 1, 0, 1, 0, 1, 1, 0, 0, 1, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 1, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 0, 0, 0, 1, 1, 0, 1, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0},
    {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0},
    {1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0},
};

void SetupCullingGroups() {
    SonicteamUSA::System::BitTable table(CULLING_GROUP_COUNT, CULLING_GROUP_COUNT, false);
    for (int i = 0; i < CULLING_GROUP_COUNT; i++) {
        for (int j = 0; j < CULLING_GROUP_COUNT; j++) {
            if (s_cullingGroupTable[i][j] != 0) {
                table.Set(i, j);
            } else {
                table.Reset(i, j);
            }
        }
    }
    CharaColliManagerSingleton::Instance()->SetGroupCount(CULLING_GROUP_COUNT);
    CharaColliManagerSingleton::Instance()->m_groupTable = table;
}
