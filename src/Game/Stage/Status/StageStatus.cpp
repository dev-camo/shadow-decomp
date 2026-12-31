/* StageStatus and PlayerStageStatus. The file name is inferred from the class name. The functions
 * use a 0.0f of their own and not StageManager's, and they follow the shared pointer functions of
 * StageManager in all three releases. */
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"

StageStatus::StageStatus() {
    Reset(true);
}

void StageStatus::Reset(bool resetLives) {
    m_savePoints.Reset();
    m_gauges.Reset(g_gaugeMax);
    m_keys.Reset();
    for (int i = 0; i < 2; i++) {
        PlayerStageStatus *player = GetPlayer(i);

        player->m_buttons.Reset();
        player->m_bullets.Set(0);
        player->m_rings.Reset();
        player->m_scores.Reset();
        player->m_vehicle.SetHealth(0.0f);
        if (resetLives) {
            player->m_lives.Reset();
        }
    }
    if (!resetLives) {
        if (m_players[0].m_lives.Get() > 0) {
            m_players[0].m_lives.Add(-1);
        } else {
            m_players[0].m_lives.Add(-m_players[0].m_lives.Get());
            m_players[0].m_lives.Add(5);
        }
    }
}

void StageStatus::Continue() {
    m_gauges.Reset(g_gaugeMax);
    g_gameState.clock.stageFrameCount = m_savePoints.m_savedFrame;
    g_gameState.clock.stageTime = m_savePoints.m_savedTime;
    if (m_players[0].m_lives.Get() > 0) {
        m_players[0].m_lives.Add(-1);
    }
    for (int i = 0; i < 2; i++) {
        PlayerStageStatus *player = GetPlayer(i);

        player->m_buttons.Reset();
        player->m_bullets.Set(0);
        player->m_rings.Reset();
        player->m_scores.Reset();
        player->m_vehicle.SetHealth(0.0f);
    }
}

PlayerStageStatus *StageStatus::GetPlayer(int index) {
    if (index >= 0) {
        return &m_players[index];
    }
    return 0;
}

void PlayerStageStatus::AddRings(int amount) {
    m_lives.Add(m_rings.Add(amount));
}
