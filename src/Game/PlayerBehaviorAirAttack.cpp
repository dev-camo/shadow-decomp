/* Player::Behavior::AirAttack (class name from RTTI): player aerial attack behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorAirAttack.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/WeaponBase.h"

namespace Player {
namespace Behavior {

static const char *s_name = "AirAttack";

AirAttack::AirAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::AirAttack) {}

AirAttack::~AirAttack() {}

bool AirAttack::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    return previousId != Type::AirAttack;
}

void AirAttack::Initialize(Type::Id, const InitializeArgs &) {
    m_state = 0;
    m_player->m_status.Set(PlayerStatus::AirAttack);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        switch (m_player->m_weapon->UnkSlot6()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Cannon:
        case Weapon::Type::Laser:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->UnkSlot8();
            m_timer = 0.3f;
            m_state = 2;
            break;
        case Weapon::Type::Lockon:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->UnkSlot8();
            m_state = 3;
            break;
        case Weapon::Type::Stick:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_ATTACK_STICK, 0.0f);
            break;
        case Weapon::Type::Vacuum:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->UnkSlot8();
            m_state = 6;
            break;
        }
        m_hasWeapon = true;
    } else {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_ATTACK, 0.0f);
        m_hasWeapon = false;
    }
    m_player->m_effect->StartAirJet();
}

void AirAttack::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::AirAttack);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_effect->StopAirJet();
}

void AirAttack::OnCommand(CharCommand *command) {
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
        if (IsMotionEnd(m_player)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case 2:
        fn_8007A5B8(dt);
        if (m_player->m_weapon->UnkSlot17()) {
            m_player->m_motion->SetMotionParameter(1.0f);
            m_timer = 0.3f;
        }
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case 3:
        m_state = 4;
        break;
    case 4:
        TurnToMoveDirection(m_player, 2.0f * dt);
        if (m_player->m_weapon->UnkSlot17()) {
            m_player->m_motion->SetMotionParameter(1.0f);
        }
        if (!m_player->m_weapon->UnkSlot16()) {
            m_timer = 0.125f;
            m_state = 5;
        }
        break;
    case 5:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case 6:
        m_state = 7;
        break;
    case 7:
        TurnToMoveDirection(m_player, 2.0f * dt);
        if (!m_player->m_weapon->UnkSlot16()) {
            m_timer = 0.125f;
            m_state = 5;
        }
        break;
    }

    if (m_hasWeapon && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void AirAttack::fn_8007A5B8(float dt) {
    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        TurnToDirection(m_player, GetCameraForward(m_player), 2.0f * dt);
    } else {
        TurnToMoveDirection(m_player, 2.0f * dt);
    }
}

void AirAttack::PrintDebug() {}

Behavior *AirAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new AirAttack(player);
}

void AirAttack::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_airAttackBehaviorDesc = {AirAttack::Create, AirAttack::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
