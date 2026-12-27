/* fn_801DDDD4 and its 18 by 18 table, which it installs in the CharaColliManager (file name
 * unknown). The table ends 4 bytes before an 8-byte boundary in .rodata, and the class name string
 * of Game/DeltaMorphAnimManagerTask.cpp starts at that boundary instead of right after the table,
 * as the .rodata of a new file does; so the table and this function are a file of their own. */
#include "Game/fn_801DDDD4.h"
#include "Game/BitTable.h"
#include "Game/CharaColliManager.h"

/* Which groups are tested against each other: row x has a 1 in column y when group x is tested
 * against group y. The table is symmetric but for one pair: group 12 is tested against group 9, but
 * not group 9 against group 12. */
static const u8 lbl_804D0C98[18][18] = {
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

extern "C" void fn_801DDDD4(void) {
    SonicteamUSA::System::BitTable table(18, 18, false);
    for (int i = 0; i < 18; i++) {
        for (int j = 0; j < 18; j++) {
            if (lbl_804D0C98[i][j] != 0) {
                table.fn_80039D0C(i, j);
            } else {
                table.fn_80039CD8(i, j);
            }
        }
    }
    CharaColliManagerSingleton::Instance()->SetGroupCount(18);
    CharaColliManagerSingleton::Instance()->m_groupTable = table;
}
