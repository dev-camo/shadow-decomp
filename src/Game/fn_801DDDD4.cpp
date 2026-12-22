/* fn_801DDDD4 and its 18 by 18 table, which it installs in the world of WorldSingleton (file name
 * unknown). The table ends 4 bytes before an 8-byte boundary in .rodata, and the class name string
 * of Game/DeltaMorphAnimManagerTask.cpp starts at that boundary instead of right after the table,
 * as the .rodata of a new file does; so the table and this function are a file of their own. */
#include "Game/fn_801DDDD4.h"
#include "Game/BitTable.h"
#include "Game/UnkWorld_80021B08.h"

/* The table that fn_801DDDD4 copies into the world's 18 by 18 bit table, indexed by the column (x)
 * and then the row (y) passed to the bit functions: a nonzero byte sets the bit, a zero byte
 * clears it. */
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
    WorldSingleton::Instance()->fn_800C76C0(18);
    WorldSingleton::Instance()->field_0x8 = table;
}
