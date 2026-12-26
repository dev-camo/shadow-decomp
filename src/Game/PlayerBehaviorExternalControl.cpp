/* Player::Behavior::ExternalControl (class name from RTTI): external-control behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorExternalControl.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"

namespace Player {
namespace Behavior {

ExternalControl::ExternalControl(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "ExternalControl", 0x20) {}

ExternalControl::~ExternalControl() {}

void ExternalControl::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x12C:
        m_flags.Set(0);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

bool ExternalControl::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void ExternalControl::Initialize(int, const InitializeArgs &args) {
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
        controller->ReceiveCommand(new RideCommand(m_player->field_0x260, &m_player->m_position));
    }
}

void ExternalControl::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::ExternalControl);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    if ((m_controlFlags & 0x2) != 0 && !m_controller.expired()) {
        boost::shared_ptr<CharInfo> controller(m_controller.lock());
        controller->ReceiveCommand(new LeaveCommand(m_player->field_0x260, m_player->m_position));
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
    fn_8009339C(m_player, &m_player->field_0xF4);
    if (m_flags.Test(0)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
    }
}

void ExternalControl::fn_80076CA4() {}

Behavior *ExternalControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ExternalControl(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFD74 = {
    Player::Behavior::ExternalControl::Create, 0, 0};
