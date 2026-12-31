/* Player::Behavior::GroundAttack (class name from RTTI): the player strikes up to three blows on
 * the ground. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorGroundAttack.h"
#include "Game/Common/CharCommand.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Weapon/WeaponBase.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "GroundAttack";

GroundAttack::GroundAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::GroundAttack) {}

GroundAttack::~GroundAttack() {}

bool GroundAttack::CanInitialize(Type::Id, const InitializeArgs &) {
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) &&
        m_player->m_weapon->GetType() != Weapon::Type::Stick) {
        return false;
    }
    return true;
}

void GroundAttack::Initialize(Type::Id, const InitializeArgs &) {
    m_combination = 1;
    m_flags.Clear();
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        switch (m_player->m_weapon->GetType()) {
        case Weapon::Type::Stick:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_GROUND_ATTACK_STICK, 0.0f);
            break;
        }
        m_flags.Set(FLAG_WITH_WEAPON);
    } else {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_GROUND_ATTACK, 0.0f);
    }
    m_player->m_motionEventHandler = boost::bind(&GroundAttack::OnMotionEvent, this, _1);
}

void GroundAttack::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_motionEventHandler.Clear();
    m_player->m_velocity += m_player->m_rootMove * 60.0f;
}

void GroundAttack::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_ATTACK:
        if (!m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_flags.Set(FLAG_NEXT_ATTACK);
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_END_ATTACK:
        m_flags.Reset(FLAG_SPIN_DASH);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void GroundAttack::Update(float dt) {
    if (m_combination <= 2) {
        m_player->m_acceleration += m_player->m_inputVector * 400.0f;
        TurnToMoveDirection(m_player, 2.0f * dt);
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (m_flags.Test(FLAG_BLOW_ENDED)) {
        if (!m_flags.Test(FLAG_NEXT_ATTACK)) {
            if (m_combination == 1 && m_flags.Test(FLAG_SPIN_DASH) &&
                !m_flags.Test(FLAG_WITH_WEAPON)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::SpinDash));
            } else {
                m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
            }
            return;
        }
        m_combination++;
        m_flags.Reset(FLAG_NEXT_ATTACK);
        m_flags.Reset(FLAG_BLOW_ENDED);
    }
    if (m_flags.Test(FLAG_WITH_WEAPON) && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
    if (m_combination > 2 && !m_player->m_status.Test(PlayerStatus::HasWeapon)) {
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_status.Reset(PlayerStatus::Gravity);
    } else if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_flags.Test(FLAG_LAND)) {
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_status.Reset(PlayerStatus::Gravity);
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
        return;
    }
    if (IsMotionEnd(m_player)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        return;
    }
}

void GroundAttack::OnMotionEvent(MotionEventArgs &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
        switch (*static_cast<const int *>(event.payload)) {
        case MOTION_ATTRIBUTE_ACTION:
            m_flags.Set(FLAG_BLOW_ENDED);
            break;
        case MOTION_ATTRIBUTE_LANDING:
            m_flags.Set(FLAG_LAND);
            break;
        }
        break;
    }
}

void GroundAttack::PrintDebug() {}

Behavior *GroundAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new GroundAttack(player);
}

void GroundAttack::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_groundAttackBehaviorDesc = {GroundAttack::Create,
                                                 GroundAttack::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
