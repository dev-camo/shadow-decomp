/* The functions of LifeCount (file name from the class; StageStatus.h says why each part has a file
 * of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/LifeCount.h"
#include "Game/GameState.h"
#include "Game/StageSequenceManager.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"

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
