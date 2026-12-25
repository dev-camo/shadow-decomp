/* The rings, the save points, the scores and the vehicle's health of StageStatus. The file name is
 * unknown. */
#include "Game/StageStatus.h"
#include "Game/TGameDefaultParam.h"
#include "Game/GameState.h"
#include "Game/UnkObject_800B74B4.h"
#include <cstring>

void VehicleHealth::SetHealth(float health) {
    m_health = health;
}

void VehicleHealth::SetMaxHealth(float maxHealth) {
    m_maxHealth = maxHealth;
}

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

void RingCount::Reset() {
    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->GetRecord(g_gameState.currentStage.stageIndex);
    if (record->field_0x8 & 8) {
        m_count = 50;
    } else {
        m_count = 0;
    }
}

int RingCount::Add(int amount) {
    m_count += amount;
    if (m_count >= 1000) {
        int total = m_count;
        m_count = total % 1000;
        return total / 1000;
    } else if (m_count < 0) {
        m_count = 0;
        return 0;
    }
    return 0;
}

int RingCount::Get() const {
    return m_count;
}
