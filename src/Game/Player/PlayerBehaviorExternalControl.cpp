/* Player::Behavior::ExternalControl (class name from RTTI): something else controls the player.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorExternalControl.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"

namespace Player {
namespace Behavior {

ExternalControl::ExternalControl(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "ExternalControl", Type::ExternalControl) {}

ExternalControl::~ExternalControl() {}

void ExternalControl::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_END_EXTERNAL_CONTROL:
        m_flags.Set(FLAG_END);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

bool ExternalControl::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void ExternalControl::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsExternalControl *controlArgs =
        dynamic_cast<const InitializeArgsExternalControl *>(&args);
    m_controller = controlArgs->m_controller;
    m_position = controlArgs->m_position;
    m_rotation = controlArgs->m_rotation;
    m_controlFlags = controlArgs->m_controlFlags;
    m_flags.Clear();
    m_player->m_status.Set(PlayerStatus::ExternalControl);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    if ((m_controlFlags & CONTROL_CAN_JUMP) != 0) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    }
    if ((m_controlFlags & CONTROL_HAS_CONTROLLER) != 0 && !m_controller.expired()) {
        boost::shared_ptr<CharInfo> controller(m_controller.lock());
        controller->ReceiveCommand(new RideCommand(m_player->m_self, m_player->m_position));
    }
}

void ExternalControl::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ExternalControl);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    if ((m_controlFlags & CONTROL_HAS_CONTROLLER) != 0 && !m_controller.expired()) {
        boost::shared_ptr<CharInfo> controller(m_controller.lock());
        controller->ReceiveCommand(new LeaveCommand(m_player->m_self, m_player->m_position));
    }
}

void ExternalControl::Update(float) {
    if ((m_controlFlags & CONTROL_HAS_CONTROLLER) != 0 && m_controller.expired()) {
        m_flags.Set(FLAG_END);
    }
    if ((m_controlFlags & CONTROL_POSITION) != 0) {
        m_player->m_position = *m_position;
    }
    if ((m_controlFlags & CONTROL_ROTATION) != 0) {
        m_player->m_rotation = *m_rotation;
    }
    AlignToNormal(m_player, m_player->m_up);
    if (m_flags.Test(FLAG_END)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
    }
}

void ExternalControl::PrintDebug() {}

Behavior *ExternalControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ExternalControl(player);
}

const BehaviorDesc g_externalControlBehaviorDesc = {ExternalControl::Create, 0, 0};

} // namespace Behavior
} // namespace Player
