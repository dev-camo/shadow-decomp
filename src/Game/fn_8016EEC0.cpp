/* Gauges and counts that UnkManager_80079808 keeps for a stage. The file name is unknown. */
#include "Game/MinMax.h"
#include "Game/StageSequenceManager.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include <cstring>

extern "C" {

void fn_8016F1C8(UnkState_8016F0CC *state, int bound) {
    memset(state, 0, sizeof(*state));
    for (int i = 0; i < 2; i++) {
        state->field_0x0[i][1] = bound;
    }
}

int fn_8016F1C0(const UnkState_8016F0CC *state) {
    return state->field_0x0[0][1];
}

/* Limits a gauge to the range from 0 to its bound (name inferred). It is an inline function in the
 * original: both callers pass the same zero by reference (USA (GUPE8P) 0x805E6808), and separate
 * calls to Clamp would give each its own. The PS2 release (SLUS-21261) has the clamp in both
 * functions too (0x4518F0 and 0x4519C0), with one zero at 0x7C2908. */
static inline void ClampGauge(UnkState_8016F0CC *state, int index) {
    state->field_0x0[index][0] =
        Clamp<s32>(state->field_0x0[index][0], 0, state->field_0x0[index][1]);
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
    if (amount <= 0 && lbl_8057D6A0.field_0xA8.IsStopped()) {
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
        count->field_0x0 = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x70;
    } else if (lbl_8057D6A0.field_0xCC.field_0x0 == StageSequence::Manager::MODE_STORY) {
        if (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x0 == 0x2C6) {
            count->field_0x0 = lbl_8057D6A0.field_0xCC.field_0x5C;
        } else {
            count->field_0x0 =
                UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x64;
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
    entry->m_commandX = 0;
    entry->m_commandA = 0;
    entry->m_commandB = 0;
    entry->field_0x10 = 0;
    entry->field_0x14 = 0;
    entry->field_0x18 = 0;
}

void fn_8016EF08(UnkEntry_80178B5C *entry, int value) {
    entry->m_commandX = value;
}

void fn_8016EF00(UnkEntry_80178B5C *entry, int value) {
    entry->m_commandA = value;
}

void fn_8016EEF8(UnkEntry_80178B5C *entry, int value) {
    entry->m_commandB = value;
}

void fn_8016EEF0(UnkEntry_80178B5C *entry, int value) {
    entry->m_commandY = value;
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
    return entry->m_commandX;
}

s32 fn_8016EEC8(const UnkEntry_80178B5C *entry) {
    return entry->m_commandB;
}

s32 fn_8016EEC0(const UnkEntry_80178B5C *entry) {
    return entry->m_commandY;
}

} // extern "C"
