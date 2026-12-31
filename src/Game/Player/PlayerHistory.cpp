/* Player::PlayerHistory: the states of a player in the last updates (class and file name
 * inferred). */
#include "Game/Player/PlayerHistory.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/PlayerExecuter.h"

namespace Player {

void PlayerHistoryRecord::Save(PlayerBase *player) {
    inputVector = player->m_inputVector;
    position = player->m_position;
    velocity = player->m_velocity;
    acceleration = player->m_acceleration;
    normal = player->m_normal;
    forward = player->GetForward();
    rotation = player->m_rotation;
    boost::shared_ptr<Behavior::Behavior> behavior(player->m_executer->GetBehavior());
    behaviorName = behavior ? behavior->m_name : "";
    status = player->m_status;
    touchFlags = player->m_touchFlags;
    stageFrameCount = g_gameState.clock.stageFrameCount;
    frameTime = player->GetFrameTime()->time;
}

PlayerHistory::PlayerHistory(PlayerBase *player)
    : m_player(player), m_index(0), field_0xC(0), field_0x10(0.0f), field_0x14(0),
      m_recordCount(RECORD_COUNT) {
    m_records = new PlayerHistoryRecord[RECORD_COUNT];
    field_0x1C = 0;
}

PlayerHistoryRecord::~PlayerHistoryRecord() {}

PlayerHistory::~PlayerHistory() {
    delete[] m_records;
}

void PlayerHistory::AddRecord() {
    ++m_index;
    if (m_index >= RECORD_COUNT) {
        m_index = 0;
    }
    m_records[m_index].Save(m_player);
}

void PlayerHistory::AddCommand(const CharCommand &) {}

PlayerHistoryRecord *PlayerHistory::GetRecord(int pos) {
    pos = m_index - pos;
    if (pos < 0) {
        pos += RECORD_COUNT;
    }
    return &m_records[pos];
}

} // namespace Player
