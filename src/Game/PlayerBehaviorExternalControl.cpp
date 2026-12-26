/* Player::Behavior::ExternalControl (class name from RTTI): external-control behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorExternalControl.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"

namespace Player {
namespace Behavior {

ExternalControl::ExternalControl(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "ExternalControl", Type::ExternalControl) {}

ExternalControl::~ExternalControl() {}

void ExternalControl::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0x12C:
        m_flags.Set(0);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

bool ExternalControl::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void ExternalControl::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsExternalControl *extArgs =
        dynamic_cast<const InitializeArgsExternalControl *>(&args);
    m_controller = extArgs->field_0x8;
    m_posPtr = extArgs->field_0x10;
    m_rotPtr = extArgs->field_0x14;
    m_controlFlags = extArgs->field_0x18;
    m_flags.Clear();
    m_player->m_status.Set(PlayerStatus::ExternalControl);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    if ((m_controlFlags & 0x1) != 0) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    }
    if ((m_controlFlags & 0x2) != 0 && !m_controller.expired()) {
        boost::shared_ptr<CharInfo> controller(m_controller.lock());
        controller->ReceiveCommand(new RideCommand(m_player->m_self, &m_player->m_position));
    }
}

void ExternalControl::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ExternalControl);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    if ((m_controlFlags & 0x2) != 0 && !m_controller.expired()) {
        boost::shared_ptr<CharInfo> controller(m_controller.lock());
        controller->ReceiveCommand(new LeaveCommand(m_player->m_self, m_player->m_position));
    }
}

void ExternalControl::Update(float) {
    if ((m_controlFlags & 0x2) != 0 && m_controller.expired()) {
        m_flags.Set(0);
    }
    if ((m_controlFlags & 0x4) != 0) {
        m_player->m_position = *m_posPtr;
    }
    if ((m_controlFlags & 0x8) != 0) {
        m_player->m_rotation = *m_rotPtr;
    }
    AlignToNormal(m_player, m_player->m_up);
    if (m_flags.Test(0)) {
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
