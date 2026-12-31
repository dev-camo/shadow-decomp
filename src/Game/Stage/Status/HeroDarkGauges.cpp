/* The functions of HeroDarkGauges (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/HeroDarkGauges.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/MinMax.h"
#include <cstring>

void HeroDarkGauges::Reset(int max) {
    memset(m_states, 0, sizeof(m_states));
    for (int i = 0; i < 2; i++) {
        m_states[i].max = max;
    }
}

int HeroDarkGauges::GetMax() const {
    return m_states[HERO].max;
}

/* Name inferred. That Set and Add share a function which the compiler expands is shown by the zero
 * that both pass to Clamp by reference: there is one of them (USA (GUPE8P) 0x805E6808), and a call
 * of Clamp in each function would give each its own. The PS2 release (SLUS-21261) expands it in
 * both as well (0x4519C0 and 0x4518F0) and has one zero (0x7C2908). */
inline void HeroDarkGauges::State::Limit() {
    value = Clamp<s32>(value, 0, max);
}

void HeroDarkGauges::Set(Kind kind, int value) {
    m_states[kind].value = value;
    m_states[kind].Limit();
}

void HeroDarkGauges::Add(Kind kind, int amount) {
    if (amount > 0) {
        for (int i = 0; i < 2; i++) {
            if (m_states[i].value >= m_states[i].max) {
                return;
            }
        }
    }
    if (m_states[kind].lockCount > 0) {
        return;
    }
    if (amount <= 0 && g_gameState.currentStage.IsStopped()) {
        return;
    }
    m_states[kind].value += amount;
    m_states[kind].Limit();
}

void HeroDarkGauges::Lock(Kind kind) {
    m_states[kind].lockCount++;
}

void HeroDarkGauges::Unlock(Kind kind) {
    if (m_states[kind].lockCount > 0) {
        m_states[kind].lockCount--;
    }
}
