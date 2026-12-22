/* Stage counters, checkpoints and gauges for UnkManager_80079808. The file name is
 * unknown. Checkpoint names are inferred from the save point and player spawn code. */
#include "Game/UnkManager_80079808.h"
#include "Game/TGameDefaultParam.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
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

const s32 &fn_8016F268(const s32 &a, const s32 &b) {
    return a < b ? a : b;
}

const s32 &fn_8016F250(const s32 &a, const s32 &b) {
    return a >= b ? a : b;
}

const s32 &fn_8016F21C(const s32 &value, const s32 &low, const s32 &high) {
    return fn_8016F268(fn_8016F250(value, low), high);
}

void fn_8016F1C8(UnkState_8016F0CC *state, int bound) {
    memset(state, 0, sizeof(*state));
    for (int i = 0; i < 2; i++) {
        state->field_0x0[i][1] = bound;
    }
}

int fn_8016F1C0(const UnkState_8016F0CC *state) {
    return state->field_0x0[0][1];
}

/* Matching workaround: the inline helper is inferred. Both callers pass the same zero
 * by reference (USA 0x805E6808). Separate calls to fn_8016F21C give each its own zero.
 * Revisit if the original gauge type or lower bound is found. */
static inline void ClampGauge(UnkState_8016F0CC *state, int index) {
    state->field_0x0[index][0] =
        fn_8016F21C(state->field_0x0[index][0], 0, state->field_0x0[index][1]);
}

void fn_8016F178(UnkState_8016F0CC *state, int index, int value) {
    state->field_0x0[index][0] = value;
    ClampGauge(state, index);
}

void fn_8016F0CC(UnkState_8016F0CC *state, int index, int amount) {
    if (amount > 0) {
        for (int i = 0; i < 2; i++) {
            if (state->field_0x0[i][0] >= state->field_0x0[i][1]) {
                return;
            }
        }
    }
    if (state->field_0x0[index][2] > 0) {
        return;
    }
    if (amount <= 0 && lbl_8057D6A0.field_0xA8.field_0x20 != 0) {
        return;
    }
    state->field_0x0[index][0] += amount;
    ClampGauge(state, index);
}

void fn_8016F0B4(UnkState_8016F0CC *state, int index) {
    state->field_0x0[index][2]++;
}

void fn_8016F094(UnkState_8016F0CC *state, int index) {
    if (state->field_0x0[index][2] > 0) {
        state->field_0x0[index][2]--;
    }
}

void fn_8016EFE8(UnkCount_8016EF8C *count) {
    if (lbl_8057D6A0.field_0xCC.field_0x59 != 0) {
        count->field_0x0 = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x70;
    } else if (lbl_8057D6A0.field_0xCC.field_0x0 == 1) {
        if (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x0 == 0x2C6) {
            count->field_0x0 = lbl_8057D6A0.field_0xCC.field_0x5C;
        } else {
            count->field_0x0 = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.field_0x64;
        }
    } else {
        count->field_0x0 = 5;
    }
    count->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
}

s32 fn_8016EF8C(UnkCount_8016EF8C *count, int amount) {
    if (amount == 0) {
        return count->field_0x0;
    }
    count->field_0x0 += amount;
    if (count->field_0x0 > 99) {
        count->field_0x0 = 99;
    } else if (count->field_0x0 < 0) {
        count->field_0x0 = 0;
    }
    count->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
    return count->field_0x0;
}

s32 fn_8016EF84(const UnkCount_8016EF8C *count) {
    return count->field_0x0;
}

u32 fn_8016EF7C(const UnkCount_8016EF8C *count) {
    return count->field_0x4;
}

void fn_8016EF74(s32 *count, int value) {
    *count = value;
}

s32 fn_8016EF38(s32 *count, int amount) {
    *count += amount;
    if (*count >= 999) {
        *count = 999;
    } else if (*count < 0) {
        *count = 0;
    }
    return *count;
}

s32 fn_8016EF30(const s32 *count) {
    return *count;
}

void fn_8016EF10(UnkEntry_80178B5C *entry) {
    entry->field_0x0 = 0;
    entry->field_0x4 = 0;
    entry->field_0x8 = 0;
    entry->field_0x10 = 0;
    entry->field_0x14 = 0;
    entry->field_0x18 = 0;
}

void fn_8016EF08(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x0 = value;
}

void fn_8016EF00(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x4 = value;
}

void fn_8016EEF8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x8 = value;
}

void fn_8016EEF0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0xC = value;
}

void fn_8016EEE8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x10 = value;
}

void fn_8016EEE0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x14 = value;
}

void fn_8016EED8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x18 = value;
}

s32 fn_8016EED0(const UnkEntry_80178B5C *entry) {
    return entry->field_0x0;
}

s32 fn_8016EEC8(const UnkEntry_80178B5C *entry) {
    return entry->field_0x8;
}

s32 fn_8016EEC0(const UnkEntry_80178B5C *entry) {
    return entry->field_0xC;
}

} // extern "C"
