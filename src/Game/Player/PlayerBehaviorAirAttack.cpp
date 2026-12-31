/* Player::Behavior::AirAttack (class name from RTTI): the player attacks in the air. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorAirAttack.h"
#include "Game/Common/CharCommand.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Weapon/WeaponBase.h"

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
    m_mode = MODE_STRIKE;
    m_player->m_status.Set(PlayerStatus::AirAttack);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        switch (m_player->m_weapon->GetType()) {
        case Weapon::Type::Gun:
        case Weapon::Type::Cannon:
        case Weapon::Type::Laser:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->StartUse();
            m_timer = 0.3f;
            m_mode = MODE_SHOOT;
            break;
        case Weapon::Type::Lockon:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->StartUse();
            m_mode = MODE_LOCKON_START;
            break;
        case Weapon::Type::Stick:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_ATTACK_STICK, 0.0f);
            break;
        case Weapon::Type::Vacuum:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_AIR_SHOT, 0.0f);
            m_player->m_weapon->StartUse();
            m_mode = MODE_VACUUM_START;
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
    case PlayerCommand::TYPE_START_ATTACK:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_END_ATTACK:
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void AirAttack::Update(float dt) {
    switch (m_mode) {
    case MODE_STRIKE:
        if (IsMotionEnd(m_player)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case MODE_SHOOT:
        UpdateRotation(dt);
        if (m_player->m_weapon->HasFired()) {
            m_player->m_motion->SetMotionParameter(1.0f);
            m_timer = 0.3f;
        }
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case MODE_LOCKON_START:
        m_mode = MODE_LOCKON;
        break;
    case MODE_LOCKON:
        TurnToMoveDirection(m_player, 2.0f * dt);
        if (m_player->m_weapon->HasFired()) {
            m_player->m_motion->SetMotionParameter(1.0f);
        }
        if (!m_player->m_weapon->IsAttacking()) {
            m_timer = 0.125f;
            m_mode = MODE_FINISH;
        }
        break;
    case MODE_FINISH:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    case MODE_VACUUM_START:
        m_mode = MODE_VACUUM;
        break;
    case MODE_VACUUM:
        TurnToMoveDirection(m_player, 2.0f * dt);
        if (!m_player->m_weapon->IsAttacking()) {
            m_timer = 0.125f;
            m_mode = MODE_FINISH;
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

void AirAttack::UpdateRotation(float dt) {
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
