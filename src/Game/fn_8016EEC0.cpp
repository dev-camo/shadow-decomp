/* The buttons, the bullets, the lives and the gauges of StageStatus. The file name is unknown. */
#include "Game/StageSequenceManager.h"
#include "Game/StageStatus.h"
#include "Game/MinMax.h"
#include "Game/GameState.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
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

void LifeCount::Reset() {
    if (g_gameState.sequence.isHardMode) {
        m_count = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x70;
    } else if (g_gameState.sequence.mode == StageSequence::Manager::MODE_STORY) {
        if (UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x0 == 0x2C6) {
            m_count = g_gameState.sequence.lastStoryLives;
        } else {
            m_count = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x64;
        }
    } else {
        m_count = 5;
    }
    m_changeFrame = g_gameState.clock.stageFrameCount;
}

int LifeCount::Add(int amount) {
    if (amount == 0) {
        return m_count;
    }
    m_count += amount;
    if (m_count > 99) {
        m_count = 99;
    } else if (m_count < 0) {
        m_count = 0;
    }
    m_changeFrame = g_gameState.clock.stageFrameCount;
    return m_count;
}

int LifeCount::Get() const {
    return m_count;
}

u32 LifeCount::GetChangeFrame() const {
    return m_changeFrame;
}

void BulletCount::Set(int count) {
    m_count = count;
}

int BulletCount::Add(int amount) {
    m_count += amount;
    if (m_count >= 999) {
        m_count = 999;
    } else if (m_count < 0) {
        m_count = 0;
    }
    return m_count;
}

int BulletCount::Get() const {
    return m_count;
}

void ActionButtons::Reset() {
    m_commandX = COMMAND_X_NONE;
    m_commandA = COMMAND_A_NONE;
    m_commandB = COMMAND_B_NONE;
    m_weaponType = 0;
    m_weaponKind = 0;
    m_vehicleKind = 0;
}

void ActionButtons::SetCommandX(CommandX command) {
    m_commandX = command;
}

void ActionButtons::SetCommandA(CommandA command) {
    m_commandA = command;
}

void ActionButtons::SetCommandB(CommandB command) {
    m_commandB = command;
}

void ActionButtons::SetCommandY(CommandY command) {
    m_commandY = command;
}

void ActionButtons::SetWeaponType(int type) {
    m_weaponType = type;
}

void ActionButtons::SetWeaponKind(int kind) {
    m_weaponKind = kind;
}

void ActionButtons::SetVehicleKind(int kind) {
    m_vehicleKind = kind;
}

ActionButtons::CommandX ActionButtons::GetCommandX() const {
    return m_commandX;
}

ActionButtons::CommandB ActionButtons::GetCommandB() const {
    return m_commandB;
}

ActionButtons::CommandY ActionButtons::GetCommandY() const {
    return m_commandY;
}
