/* The player's 120-record history ring. The original filename and the ring's class name are
 * unknown. */
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/GameState.h"

void UnkPlayerRecord_80078CEC::fn_800A849C(Player::PlayerBase *player) {
    inputVector = player->m_inputVector;
    position = player->m_position;
    velocity = player->field_0x18;
    acceleration = player->field_0x24;
    normal = player->m_normal;
    forward = player->GetForward();
    rotation = player->m_rotation;
    boost::shared_ptr<Player::Behavior::Behavior> behavior(fn_80074200(player->m_executer));
    behaviorName = behavior.get() != 0 ? behavior->m_name : "";
    status = player->m_status;
    touchFlags = player->m_touchFlags;
    stageFrameCount = g_gameState.clock.stageFrameCount;
    frameTime = *player->field_0x60;
}

UnkPlayerHistory_800A83D0::UnkPlayerHistory_800A83D0(Player::PlayerBase *player)
    : m_player(player), m_index(0), field_0xC(0), field_0x10(0.0f), field_0x14(0),
      m_recordCount(120) {
    m_records = new UnkPlayerRecord_80078CEC[120];
    field_0x1C = 0;
}

UnkPlayerRecord_80078CEC::~UnkPlayerRecord_80078CEC() {}

UnkPlayerHistory_800A83D0::~UnkPlayerHistory_800A83D0() {
    delete[] m_records;
}

void UnkPlayerHistory_800A83D0::fn_800A82EC() {
    ++m_index;
    if (m_index >= 120) {
        m_index = 0;
    }
    m_records[m_index].fn_800A849C(m_player);
}

void UnkPlayerHistory_800A83D0::fn_800A82E8() {}

UnkPlayerRecord_80078CEC *UnkPlayerHistory_800A83D0::fn_800A82C8(int pos) {
    pos = m_index - pos;
    if (pos < 0) {
        pos += 120;
    }
    return &m_records[pos];
}
