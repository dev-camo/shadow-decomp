/* Player::Behavior::GroundAttack (class name from RTTI): player ground-attack behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGroundAttack.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/WeaponBase.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "GroundAttack";

GroundAttack::GroundAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x19) {}

GroundAttack::~GroundAttack() {}

bool GroundAttack::fn_802EB530(int, const InitializeArgs &) {
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
        m_player->m_weapon->UnkSlot6() != Weapon::Type::Stick) {
        return false;
    }
    return true;
}

void GroundAttack::Initialize(int, const InitializeArgs &) {
    m_comboStep = 1;
    m_flags.Clear();
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        switch (m_player->m_weapon->UnkSlot6()) {
        case Weapon::Type::Stick:
            m_player->m_motion->fn_8006CB7C(0x1F, 0.0f);
            break;
        }
        m_flags.Set(4);
    } else {
        m_player->m_motion->fn_8006CB7C(0x1E, 0.0f);
    }
    m_player->m_motionEventHandler = boost::bind(&GroundAttack::fn_80084108, this, _1);
}

void GroundAttack::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_motionEventHandler.Clear();
    m_player->field_0x18 += m_player->m_rootMove * 60.0f;
}

void GroundAttack::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x102:
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_flags.Set(2);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x103:
        m_flags.Reset(3);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void GroundAttack::Update(float dt) {
    if (m_comboStep <= 2) {
        m_player->field_0x24 += m_player->m_inputVector * 400.0f;
        fn_80093AF8(m_player, 2.0f * dt);
    }
    m_player->UpdatePosition();
    fn_8009728C(m_player, 0);
    if (m_flags.Test(1)) {
        if (!m_flags.Test(2)) {
            if (m_comboStep == 1 && m_flags.Test(3) && !m_flags.Test(4)) {
                m_player->m_executer->fn_800A7F14(InitializeArgs(0x12));
            } else {
                m_player->m_executer->fn_800A7F14(InitializeArgsGround(false));
            }
            return;
        }
        m_comboStep++;
        m_flags.Reset(2);
        m_flags.Reset(1);
    }
    if (m_flags.Test(4) && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(0));
        return;
    }
    if (m_comboStep > 2 && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_status.Reset(PlayerStatus::Gravity);
    } else if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if (m_flags.Test(0)) {
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_status.Reset(PlayerStatus::Gravity);
        m_player->m_executer->fn_800A7F14(InitializeArgs(3));
        return;
    }
    if (fn_800A9E1C(m_player)) {
        m_player->m_executer->fn_800A7F14(InitializeArgs(0));
        return;
    }
}

void GroundAttack::fn_80084108(MotionEventArgs &event) {
    switch (event.field_0x0) {
    case 0x5000:
        switch (*static_cast<const int *>(event.field_0x4)) {
        case 1:
            m_flags.Set(1);
            break;
        case 5:
            m_flags.Set(0);
            break;
        }
        break;
    }
}

void GroundAttack::fn_80076CA4() {}

Behavior *GroundAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new GroundAttack(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_800840B8(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B011C = {
    Player::Behavior::GroundAttack::Create, fn_800840B8, 0};
