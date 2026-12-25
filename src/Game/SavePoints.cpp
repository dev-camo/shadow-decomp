/* The functions of SavePoints (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/SavePoints.h"
#include "Game/GameState.h"
#include "Game/TGameDefaultParam.h"
#include "Game/UnkObject_800B74B4.h"

void SavePoints::Reset() {
    m_currentIndex = 0;
    m_savedFrame = 0;
    m_savedTime = 0.0f;

    const UnkRecord_801E1A24 &record =
        TGameDefaultParam::Instance()->field_0x10[UnkObject_800B74B4::Instance()->FindIndex(
            g_gameState.currentStage.GetStageId())];

    for (int player = 0; player < 2; player++) {
        m_table.points[player][0].position = record.starts[player].position;
        m_table.points[player][0].rotation = record.starts[player].rotation;
        for (int i = 0; i < 32; i++) {
            m_table.points[player][i].saved = false;
        }
    }
}

bool SavePoints::Save(const Vector3 &position, UnkRotation3 &rotation, int index) {
    if (index >= 32) {
        return false;
    }

    m_savedFrame = g_gameState.clock.stageFrameCount;
    m_savedTime = g_gameState.clock.stageTime;

    for (int player = 0; player < 2; player++) {
        m_table.points[player][index].position = position;
        m_table.points[player][index].rotation = rotation;
        m_table.points[player][index].position.x += 0.1f * player;
        m_table.points[player][index].saved = true;
    }

    if (m_currentIndex < index) {
        m_currentIndex = index;
    }
    return true;
}

int SavePoints::CountSaved() const {
    int count = 0;

    for (int i = 0; i < 32; i++) {
        if (m_table.points[0][i].saved) {
            count++;
        }
    }
    return count;
}

const Vector3 &SavePoints::GetCurrentPosition(int player) const {
    return m_table.points[player][m_currentIndex].position;
}

const UnkRotation3 &SavePoints::GetCurrentRotation(int player) const {
    return m_table.points[player][m_currentIndex].rotation;
}

const Vector3 &SavePoints::GetPosition(int index, int player) const {
    return m_table.points[player][index].position;
}
