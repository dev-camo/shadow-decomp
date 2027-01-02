/* Player::Behavior::HomingAttack (class name from RTTI): the player flies to a target and hits it.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorHomingAttack.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerBehaviorHomingJump.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Common/Target.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Player/PlayerKind.h"
#include "boost/bind.hpp"
#include <cmath>

namespace Player {
namespace Behavior {

static const char *s_name = "HomingAttack";

HomingAttack::HomingAttack(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::HomingAttack) {}

HomingAttack::~HomingAttack() {}

bool HomingAttack::CanInitialize(Type::Id, const InitializeArgs &) {
    return g_characterTable[m_player->GetCharacter()].hasHomingAttack;
}

void HomingAttack::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsHomingAttack *homingArgs =
        dynamic_cast<const InitializeArgsHomingAttack *>(&args);
    m_target = homingArgs->m_target;
    AnnounceAttack();
    m_turnRate = 8.0f;
    m_player->m_status.Set(PlayerStatus::HomingAttack);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 0.0f);
    m_player->m_collisionEventHandler = boost::bind(&HomingAttack::OnCollision, this, _1);
    m_player->m_sound->PlaySound(5);
    m_player->m_effect->StartBelt(5.0f);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_HOMING_ATTACK);
    m_player->m_attack->SetCallback(boost::bind(&HomingAttack::OnAttackHit, this, _1));
    m_mode = MODE_ATTACK;
    m_timer = 0.0f;
}

void HomingAttack::Finalize(Type::Id nextId) {
    m_player->m_status.Reset(PlayerStatus::HomingAttack);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_collisionEventHandler.Clear();
    m_player->m_effect->StopBelt();
    if (nextId != Type::HomingJump) {
        m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
        m_player->m_attack->End();
    }
    m_player->m_attack->ClearCallback();
}

void HomingAttack::Update(float dt) {
    switch (m_mode) {
    case MODE_ATTACK:
        break;
    case MODE_FALL:
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    case MODE_REBOUND:
        m_player->m_executer->ChangeBehavior(InitializeArgsHomingJump(m_player->m_worldUp, false));
        return;
    case MODE_HIGH_REBOUND:
        m_player->m_executer->ChangeBehavior(InitializeArgsHomingJump(m_player->m_worldUp, true));
        return;
    }

    m_turnRate += 10.0f * dt;
    if (m_target.expired() || !(m_target.lock()->m_flags & Target::Status::Enabled)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    m_timer += dt;
    if (m_timer > 10.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    TurnToTarget(dt);
    Vector3 forward(m_player->GetForward());
    m_player->m_acceleration += forward * 1000.0f;
    m_player->m_velocity = forward * m_player->m_velocity.Length();
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void HomingAttack::OnAttackHit(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
    boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> defender =
        param.m_defender.lock();
    if (defender->m_defense == ATTACK_LEVEL_2) {
        boost::shared_ptr<Target> target = m_target.lock();
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack =
            param.m_defender.lock();
        if (target && attack) {
            boost::shared_ptr<CharInfo> targetInfo = target->GetInfo().lock();
            boost::shared_ptr<CharInfo> defenderInfo = attack->m_owner.lock();
            if (targetInfo == defenderInfo) {
                m_mode = MODE_HIGH_REBOUND;
            }
        }
    } else if (param.m_result & ATTACK_RESULT_FLAG_HIT) {
        m_mode = MODE_REBOUND;
    } else {
        m_mode = MODE_FALL;
    }
}

/* Returns current turned towards target by the shorter way, by maxStep at most. The angles are in
 * radians (name inferred). */
static float StepAngle(float current, float target, float maxStep) {
    float diff = NormalizeAngle(target - current);
    if (std::fabs(diff) <= maxStep) {
        return target;
    }
    current += diff * std::fabs(maxStep / diff);
    return current;
}

void HomingAttack::AnnounceAttack() {
    if (!m_target.expired()) {
        boost::shared_ptr<CharInfo> targetInfo = m_target.lock()->GetInfo().lock();
        if (targetInfo) {
            targetInfo->ReceiveCommand(new AnnounceAttackCommand(
                boost::weak_ptr<CharInfo>(m_player), AnnounceAttackCommand::KIND_HOMING_ATTACK, 4));
        }
    }
}

void HomingAttack::TurnToTarget(float dt) {
    Vector3 toTarget(
        (m_target.lock()->GetClosestPoint(&m_player->m_position) - m_player->m_position)
            .Normalized());
    Vector3 targetRight(Cross(toTarget, m_player->m_normal).Normalized());
    Vector3 targetUp(Cross(targetRight, toTarget).Normalized());
    Angle3 targetRotation = ForwardUpToRotationZXY(toTarget, targetUp);

    Vector3 forward(m_player->GetForward());
    Vector3 currentRight(Cross(forward, m_player->m_normal).Normalized());
    Vector3 currentUp(Cross(currentRight, forward).Normalized());
    Angle3 currentRotation = ForwardUpToRotationZXY(forward, currentUp);

    Angle3 newRotation;
    newRotation.x = StepAngle(currentRotation.x, targetRotation.x, m_turnRate * dt);
    newRotation.y = StepAngle(currentRotation.y, targetRotation.y, m_turnRate * dt);
    newRotation.z = StepAngle(currentRotation.z, targetRotation.z, m_turnRate * dt);

    Vector3 newForward(0.0f, 0.0f, -1.0f);
    Vector3 newUp(0.0f, 1.0f, 0.0f);
    newForward = RotateVector(newForward, &newRotation, ROTATE_ORDER_ZXY);
    newUp = RotateVector(newUp, &newRotation, ROTATE_ORDER_ZXY);
    m_player->m_rotation = GetFacingRotation(m_player, newForward, newUp);
}

void HomingAttack::OnCollision(CollisionEventArgs &args) {
    if (CharaColliManagerSingleton::Instance()->HasDamageCallback(args.result)) {
        return;
    }

    if (m_mode == MODE_ATTACK) {
        m_mode = MODE_FALL;
    }
}

Behavior *HomingAttack::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new HomingAttack(player);
}

void HomingAttack::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_homingAttackBehaviorDesc = {HomingAttack::Create,
                                                 HomingAttack::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
