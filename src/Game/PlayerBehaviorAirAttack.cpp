/* Player::Behavior::AirAttack (class name from RTTI): player aerial attack behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorAirAttack.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/WeaponBase.h"

namespace Player {
namespace Behavior {

static const char *s_name = "AirAttack";

AirAttack::AirAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x1A) {}

AirAttack::~AirAttack() {}

bool AirAttack::fn_802EB530(int previousId, const InitializeArgs &) {
    return previousId != 0x1A;
}

void AirAttack::Initialize(int, const InitializeArgs &) {
    m_state = 0;
    m_player->m_status.Set(PlayerStatus::AirAttack);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        switch (m_player->field_0x238->UnkSlot6()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Cannon:
        case Weapon::Type::Laser:
            m_player->field_0x230->fn_8006CB7C(0x23, 0.0f);
            m_player->field_0x238->UnkSlot8();
            m_timer = 0.3f;
            m_state = 2;
            break;
        case Weapon::Type::Lockon:
            m_player->field_0x230->fn_8006CB7C(0x23, 0.0f);
            m_player->field_0x238->UnkSlot8();
            m_state = 3;
            break;
        case Weapon::Type::Stick:
            m_player->field_0x230->fn_8006CB7C(0x22, 0.0f);
            break;
        case Weapon::Type::Vacuum:
            m_player->field_0x230->fn_8006CB7C(0x23, 0.0f);
            m_player->field_0x238->UnkSlot8();
            m_state = 6;
            break;
        }
        m_hasWeapon = true;
    } else {
        m_player->field_0x230->fn_8006CB7C(0x21, 0.0f);
        m_hasWeapon = false;
    }
    fn_800A2D08(m_player->field_0x23C);
}

void AirAttack::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::AirAttack);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    fn_800A2CE4(m_player->field_0x23C);
}

void AirAttack::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x102:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x103:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void AirAttack::Update(float dt) {
    switch (m_state) {
    case 0:
        if (fn_800A9E1C(m_player)) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        break;
    case 2:
        fn_8007A5B8(dt);
        if (m_player->field_0x238->UnkSlot17()) {
            m_player->field_0x230->fn_800AA7B8(1.0f);
            m_timer = 0.3f;
        }
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        break;
    case 3:
        m_state = 4;
        break;
    case 4:
        fn_80093AF8(m_player, 2.0f * dt);
        if (m_player->field_0x238->UnkSlot17()) {
            m_player->field_0x230->fn_800AA7B8(1.0f);
        }
        if (!m_player->field_0x238->UnkSlot16()) {
            m_timer = 0.125f;
            m_state = 5;
        }
        break;
    case 5:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
        break;
    case 6:
        m_state = 7;
        break;
    case 7:
        fn_80093AF8(m_player, 2.0f * dt);
        if (!m_player->field_0x238->UnkSlot16()) {
            m_timer = 0.125f;
            m_state = 5;
        }
        break;
    }

    if (m_hasWeapon && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
}

void AirAttack::fn_8007A5B8(float dt) {
    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        fn_80093BA0(m_player, fn_80093FC0(m_player), 2.0f * dt);
    } else {
        fn_80093AF8(m_player, 2.0f * dt);
    }
}

void AirAttack::fn_80076CA4() {}

Behavior *AirAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new AirAttack(player);
}

void AirAttack::Init(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF784 = {
    &Player::Behavior::AirAttack::Create,
    &Player::Behavior::AirAttack::Init,
    0,
};
