/* The grid cell tracker of EggLastMech::EggLastMech (ArenaGrid) and GetArenaCenter (class,
 * function and file names inferred; no RTTI record). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

/* Half the width of a grid cell's centre band (name inferred). */
static const float s_cellHalfWidth = MetersToUnits(20.0f);

namespace EggLastMech {

ArenaGrid::ArenaGrid(EggLastMech *mech) : m_mech(mech) {
    for (int i = 0; i < 2; i++) {
        m_cell[i] = -1;
        m_prevCell[i] = -1;
        m_cellTime[i] = 0.0f;
    }
    m_chars[0] = m_mech->GetPlayer();
    m_chars[1] = m_mech->GetWeakSelf();
}

ArenaGrid::~ArenaGrid() {}

void ArenaGrid::Update() {
    for (int i = 0; i < 2; i++) {
        boost::shared_ptr<CharInfo> chara = m_chars[i].lock();

        if (!chara) {
            SetCell(i, -1);
            return;
        }

        int row = chara->m_position.z < -s_cellHalfWidth  ? 10
                  : chara->m_position.z < s_cellHalfWidth ? 20
                                                          : 30;
        int column = chara->m_position.x < -s_cellHalfWidth  ? 1
                     : chara->m_position.x < s_cellHalfWidth ? 2
                                                             : 3;
        SetCell(i, row + column);

        if (chara->GetFrameTime()) {
            m_cellTime[i] += chara->GetFrameTime()->time;
        } else {
            m_cellTime[i] += g_gameState.frameTime.play.time;
        }
    }
}

int ArenaGrid::GetCellDistance() {
    if (GetPlayerCell() == GetBossCell()) {
        return 0;
    }

    /* The cells are read again from here on, as in the PS2 release (SLUS-21261, 0x63FBB8 and
     * 0x63FBC8). */
    int player = GetPlayerCell();
    if (player == 22) {
        return 2;
    }

    int boss = GetBossCell();

    /* The cell on the other side of the centre. The boss's row and column are divided here and
     * again below, as in the North American Xbox release (0x112348 and 0x112380).
     * Matching workaround: the two variables take a second value, which keeps 4 - row in a register
     * of its own (r7 at USA (GUPE8P) 0x803349E4). Where each variable has one value, 14 to 24 of
     * the function's 52 words differ: with own names for the opposite row and column, the
     * expression in the condition, a variable for the opposite cell, the quotients kept for the
     * tests below, and inline functions for the opposite cell, for the cell of a row and a column
     * or for the row and the column of a cell. Revisit if a form of that kind gives this code. */
    int row = boss / 10;
    int column = boss % 10;
    row = 4 - row;
    column = 4 - column;
    if (player == row * 10 + column) {
        return 4;
    }

    int playerRow = player / 10;
    int playerColumn = player % 10;
    int bossRow = boss / 10;
    int bossColumn = boss % 10;
    if (IsBossInCorner() && playerRow != bossRow && playerColumn != bossColumn) {
        return 3;
    }

    int rowDistance = playerRow > bossRow ? playerRow - bossRow : bossRow - playerRow;
    int columnDistance =
        playerColumn > bossColumn ? playerColumn - bossColumn : bossColumn - playerColumn;
    return rowDistance + columnDistance;
}

bool ArenaGrid::IsBossInCorner() {
    int cell = GetBossCell();
    if (cell == 11 || cell == 13 || cell == 31 || cell == 33) {
        return true;
    }
    return false;
}

Vector3 GetArenaCenter() {
    if (g_gameState.currentStage.stage == Stage::BossEggmanRobbo_0615) {
        return Vector3(0.0f, 20.0f, 0.0f);
    }
    return g_zeroVector;
}

} // namespace EggLastMech
