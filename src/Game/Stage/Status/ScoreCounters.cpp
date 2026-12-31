/* The functions of ScoreCounters (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/ScoreCounters.h"
#include "Game/GameState/GameState.h"
#include <cstring>

void ScoreCounters::Reset() {
    m_normalScore = 0;
    m_heroScore = 0;
    m_darkScore = 0;
    memset(m_changeFrames, 0, sizeof(m_changeFrames));
}

void ScoreCounters::Add(Kind kind, int amount) {
    if (amount == 0) {
        return;
    }
    switch (kind) {
    case NORMAL:
        m_normalScore += amount;
        break;
    case HERO:
        m_heroScore += amount;
        break;
    case DARK:
        m_darkScore += amount;
        break;
    }
    m_changeFrames[kind] = g_gameState.clock.stageFrameCount;
}
