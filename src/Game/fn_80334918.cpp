/* The grid cell tracker of EggLastMech::EggLastMech (Unk80334C78) and a helper of the boss's
 * states (placeholder file name; no RTTI record). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Not yet matching: fn_803349A0 and fn_80334A70 differ (see configure.py). */
#include "Game/CharInfo.h"
#include "Game/EggLastMech.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

/* Half the width of a grid cell's centre band (name inferred).
 * Matching workaround: the original's static initialiser stores 200.0f here at startup;
 * UnkStartupFloat_800E2570 supplies that dynamic initialisation, as in PoleHolder.cpp.
 * Revisit when the original initialiser is known. */
static const float s_cellHalfWidth = UnkStartupFloat_800E2570(200.0f).value;

namespace EggLastMech {

Unk80334C78::Unk80334C78(EggLastMech *mech) : m_mech(mech) {
    for (int i = 0; i < 2; i++) {
        m_cell[i] = -1;
        m_prevCell[i] = -1;
        m_cellTime[i] = 0.0f;
    }
    m_chars[0] = m_mech->fn_802FB1B8();
    m_chars[1] = m_mech->fn_802FB430();
}

Unk80334C78::~Unk80334C78() {}

void Unk80334C78::fn_80334A70() {
    for (int i = 0; i < 2; i++) {
        boost::shared_ptr<CharInfo> chara = m_chars[i].lock();

        if (chara.get() == 0) {
            if (m_cell[i] != -1) {
                m_prevCell[i] = m_cell[i];
                m_cell[i] = -1;
                m_cellTime[i] = 0.0f;
            }
            return;
        }

        int row;
        if (chara->m_position.z < -s_cellHalfWidth) {
            row = 10;
        } else if (chara->m_position.z < s_cellHalfWidth) {
            row = 20;
        } else {
            row = 30;
        }

        int column;
        if (chara->m_position.x < -s_cellHalfWidth) {
            column = 1;
        } else if (chara->m_position.x < s_cellHalfWidth) {
            column = 2;
        } else {
            column = 3;
        }

        int cell = row + column;
        if (m_cell[i] != cell) {
            m_prevCell[i] = m_cell[i];
            m_cell[i] = cell;
            m_cellTime[i] = 0.0f;
        }

        if (chara->field_0x60 != 0) {
            m_cellTime[i] += *chara->field_0x60;
        } else {
            m_cellTime[i] += lbl_8057D6A0.field_0xC.field_0xC;
        }
    }
}

int Unk80334C78::fn_803349A0() {
    int player = m_cell[0];
    int boss = m_cell[1];

    if (player == boss) {
        return 0;
    }
    if (player == 22) {
        return 2;
    }

    int bossRow = boss / 10;
    int bossColumn = boss % 10;
    if (player == (4 - bossRow) * 10 + (4 - bossColumn)) {
        return 4;
    }

    int playerRow = player / 10;
    int playerColumn = player % 10;
    if (fn_8033496C() && playerRow != bossRow && playerColumn != bossColumn) {
        return 3;
    }

    int rowDistance = playerRow > bossRow ? playerRow - bossRow : bossRow - playerRow;
    int columnDistance =
        playerColumn > bossColumn ? playerColumn - bossColumn : bossColumn - playerColumn;
    return rowDistance + columnDistance;
}

bool Unk80334C78::fn_8033496C() {
    int cell = m_cell[1];
    if (cell == 11 || cell == 13 || cell == 31 || cell == 33) {
        return true;
    }
    return false;
}

Fn8040Vector3 fn_80334918() {
    if (lbl_8057D6A0.field_0xA8.field_0x4 == 40) {
        return Fn8040Vector3(0.0f, 20.0f, 0.0f);
    }
    return lbl_805E07A0;
}

} // namespace EggLastMech
