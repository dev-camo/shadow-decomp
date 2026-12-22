/* Checkpoints, meters and counters that UnkManager_80079808 keeps for a stage. The file name is
 * unknown. Checkpoint names are inferred from the save point and player spawn code. */
#include "Game/UnkManager_80079808.h"
#include "Game/TGameDefaultParam.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_8040_vector_types.h"
#include <cstring>

extern "C" {

void fn_8016F674(float *meter, float value) {
    meter[0] = value;
}

void fn_8016F66C(float *meter, float value) {
    meter[1] = value;
}

void fn_8016F62C(UnkCounters_8016F5B8 *counters) {
    counters->field_0x0[0] = 0;
    counters->field_0x0[1] = 0;
    counters->field_0x0[2] = 0;
    memset(counters->field_0xC, 0, sizeof(counters->field_0xC));
}

void fn_8016F5B8(UnkCounters_8016F5B8 *counters, int index, int amount) {
    if (amount == 0) {
        return;
    }
    switch (index) {
    case 0:
        counters->field_0x0[0] += amount;
        break;
    case 1:
        counters->field_0x0[1] += amount;
        break;
    case 2:
        counters->field_0x0[2] += amount;
        break;
    }
    counters->field_0xC[index] = lbl_8057D6A0.field_0x88.field_0x8;
}

} // extern "C"

/* Non-matching in all three releases. The stage number is held in a different register
 * across the table lookup, changing the words at +0x30 and +0x38. */
void UnkCheckpoints_80178D9C::ResetCheckpoints() {
    m_currentIndex = 0;
    m_savedFrame = 0;
    m_savedTime = 0.0f;

    const int stageId = lbl_8057D6A0.field_0xA8.field_0x0;
    const UnkRecord_801E1A24 &record =
        TGameDefaultParam::Instance()
            ->field_0x10[UnkObject_800B74B4::Instance()->FindIndex(stageId)];

    for (int player = 0; player < 2; player++) {
        m_checkpoints[player][0].m_position = record.starts[player].position;
        m_checkpoints[player][0].m_rotation = record.starts[player].rotation;
        for (int i = 0; i < 32; i++) {
            m_checkpoints[player][i].m_saved = false;
        }
    }
}

bool UnkCheckpoints_80178D9C::SaveCheckpoint(const Fn8040Vector3 &position, UnkRotation3 &rotation,
                                             int index) {
    if (index >= 32) {
        return false;
    }

    m_savedFrame = lbl_8057D6A0.field_0x88.field_0x8;
    m_savedTime = lbl_8057D6A0.field_0x88.field_0xC;

    /* The second player starts 0.1 units farther along the x axis. */
    for (int player = 0; player < 2; player++) {
        m_checkpoints[player][index].m_position = position;
        m_checkpoints[player][index].m_rotation = rotation;
        m_checkpoints[player][index].m_position.x += 0.1f * player;
        m_checkpoints[player][index].m_saved = true;
    }

    if (m_currentIndex < index) {
        m_currentIndex = index;
    }
    return true;
}

int UnkCheckpoints_80178D9C::CountCheckpoints() const {
    int count = 0;

    for (int i = 0; i < 32; i++) {
        if (m_checkpoints[0][i].m_saved) {
            count++;
        }
    }
    return count;
}

const Fn8040Vector3 &UnkCheckpoints_80178D9C::GetCurrentPosition(s32 player) const {
    return m_checkpoints[player][m_currentIndex].m_position;
}

const UnkRotation3 &UnkCheckpoints_80178D9C::GetCurrentRotation(s32 player) const {
    return m_checkpoints[player][m_currentIndex].m_rotation;
}

const Fn8040Vector3 &UnkCheckpoints_80178D9C::GetCheckpointPosition(int index, int player) const {
    return m_checkpoints[player][index].m_position;
}

extern "C" {

void fn_8016F2DC(s32 *word) {
    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->GetRecord(lbl_8057D6A0.field_0xA8.field_0x4);
    if (record->field_0x8 & 8) {
        *word = 50;
    } else {
        *word = 0;
    }
}

s32 fn_8016F288(s32 *value, int amount) {
    *value += amount;
    if (*value >= 1000) {
        s32 v = *value;
        *value = v % 1000;
        return v / 1000;
    } else if (*value < 0) {
        *value = 0;
        return 0;
    }
    return 0;
}

s32 fn_8016F280(const s32 *value) {
    return *value;
}

} // extern "C"
