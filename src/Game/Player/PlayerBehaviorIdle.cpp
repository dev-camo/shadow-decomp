/* Player::Behavior::Idle (class name from RTTI): the player stands and waits. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/PlayerBehaviorIdle.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Idle";

Idle::Idle(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Idle) {}

Idle::~Idle() {}

void Idle::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_WAIT_TALKING:
        m_waitTalkingCount++;
        if (m_waitTalkingCount >= 5 && !m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_waitTalkingCount = 0;
            m_player->m_motion->SetMotionParameter(-2.0f);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        break;
    }
}

bool Idle::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Idle::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_abilities.Set(PlayerAbility::WaitTalking);
    m_player->m_motion->SetLookAtTarget(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
    m_waitTalkingCount = 0;
}

void Idle::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_status.Reset(PlayerStatus::StandStill);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::WaitTalking);
    m_player->m_motion->SetLookAtTarget(false);
}

void Idle::Update(float) {
    if (!m_player->m_status.Test(PlayerStatus::Loaded2)) {
        return;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);

    if (CanStandStill(m_player) && !m_player->m_status.Test(PlayerStatus::HasInput) &&
        IsNearZero(m_player->m_velocity) && m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_status.Set(PlayerStatus::StandStill);
    } else {
        m_player->m_status.Reset(PlayerStatus::StandStill);
    }

    if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    if (m_player->m_velocity.LengthSquared() > 25.0f ||
        m_player->m_status.Test(PlayerStatus::HasInput)) {
        m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
        return;
    }
}

Behavior *Idle::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Idle(player);
}

void Idle::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_idleBehaviorDesc = {Idle::Create, Idle::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
