/* Player::Behavior::Stream (class name from RTTI): the player floats in the air stream of a fan.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorStream.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Stream";

Stream::Stream(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Stream) {}

Stream::~Stream() {}

bool Stream::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Stream::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_motion->SetMotion(PlayerMotion::STATE_STREAM, 0.0f);
    m_player->m_status.Set(PlayerStatus::Stream);
    m_player->DropHeldObject();
}

void Stream::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Stream);
}

void Stream::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_STREAM:
        if (static_cast<StreamCommand *>(command)->m_enable == 0) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void Stream::Update(float) {
    m_player->m_acceleration += m_player->m_inputVector * 220.0f;
    m_player->UpdatePosition();
    m_player->m_status.Reset(PlayerStatus::OnGround);
    MoveWithCollision(m_player, 0);
}

Behavior *Stream::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Stream(player);
}

void Stream::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_streamBehaviorDesc = {Stream::Create, Stream::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
