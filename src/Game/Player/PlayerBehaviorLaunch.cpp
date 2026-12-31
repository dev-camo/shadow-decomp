/* Player::Behavior::Launch (class name from RTTI): the player flies where a gadget has launched it.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorLaunch.h"
#include <cmath>
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/GameState/GameState.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Launch";

Launch::Launch(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Launch) {}

Launch::~Launch() {}

bool Launch::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Launch::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsLaunch &launchArgs = static_cast<const InitializeArgsLaunch &>(args);
    m_flags.Clear();
    m_launchDir = m_player->m_velocity.Normalized();
    if ((launchArgs.m_flags & InitializeArgsLaunch::FLAG_ATTACK) != 0) {
        m_flags.Set(FLAG_ATTACK);
    }
    if ((launchArgs.m_flags & InitializeArgsLaunch::FLAG_AIM_WITH_BODY) != 0) {
        m_player->m_status.Set(PlayerStatus::AimWithBody);
    }
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    if (m_flags.Test(FLAG_ATTACK)) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 0.0f);
        m_player->m_abilities.Set(PlayerAbility::HomingAttack);
        m_player->m_abilities.Set(PlayerAbility::Attack);
        m_player->m_status.Set(PlayerStatus::BehaviorAttack);
        m_player->m_attack->Start(Attack::KIND_JUMP);
    } else {
        m_player->m_abilities.Set(PlayerAbility::UseWeapon);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_LAUNCH, 0.0f);
        if (m_player->GetUserID() != -1 && !g_gameState.currentStage.isTwoPlayer) {
            m_player->m_effect->LaunchEffectFollowingNode(PlayerMotion::NODE_PLAYER,
                                                          COMMON_EFFECT_BLUR);
        }
    }
}

void Launch::Finalize(Type::Id nextId) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::AimWithBody);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_motion->SetLookAtTarget(false);
    if (m_flags.Test(FLAG_ATTACK)) {
        if (nextId != Type::Fall) {
            m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
        }
        m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
        m_player->m_attack->End();
    }
}

void Launch::OnCommand(CharCommand *) {}

void Launch::Update(float dt) {
    m_player->m_acceleration += m_player->m_inputVector * 220.0f;
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (m_player->m_touchFlags.Test(PlayerTouch::LaunchContinue)) {
        m_player->m_status.Set(PlayerStatus::AimWithBody);
    } else {
        float dot = Dot(m_player->m_velocity.Normalized(), m_launchDir);
        if (dot <= std::cos(DegreesToRadians(45.0f))) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
            return;
        }
    }

    if (m_player->m_motion->IsAimed()) {
        m_player->m_motion->SetLookAtTarget(true);
    }

    if (m_flags.Test(FLAG_ATTACK)) {
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            TurnToMoveDirection(m_player, 12.0f * dt);
        }
    } else {
        Vector3 forward(m_player->m_velocity.Normalized());
        Vector3 up(m_player->GetUp());
        float dot = Dot(up, forward);
        if (dot < -0.998f) {
            up = m_player->GetForward();
        } else if (dot > 0.998f) {
            up = -m_player->GetForward();
        }
        Angle3 targetRotation = GetFacingRotation(m_player, forward, up);
        m_player->m_rotation =
            SlerpRotation(&m_player->m_rotation, &targetRotation, ROTATE_ORDER_ZXY, 12.0f * dt);
    }
}

Behavior *Launch::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Launch(player);
}

void Launch::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_launchBehaviorDesc = {Launch::Create, Launch::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
