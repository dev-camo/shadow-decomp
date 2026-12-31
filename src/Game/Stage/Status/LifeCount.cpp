/* The functions of LifeCount (file name from the class; StageStatus.h says why each part has a file
 * of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/LifeCount.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"

void LifeCount::Reset() {
    if (g_gameState.sequence.isHardMode) {
        m_count = SaveData::Instance()->m_current.game.progress.hardModeLives;
    } else if (g_gameState.sequence.mode == StageSequence::Manager::MODE_STORY) {
        if (StageInfoTable::Instance()->FindRecord(-1)->stageNumber == 710) {
            m_count = g_gameState.sequence.lastStoryLives;
        } else {
            m_count = SaveData::Instance()->m_current.game.progress.lives;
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
