/* Player::Behavior::Sliding (class name from RTTI): the player slides along the ground. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorSliding.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Sliding";

/* The radius of the player's collision sphere while sliding, and how much it changes per update
 * (names inferred). */
static const float s_minRadius = MetersToUnits(0.2f);
static const float s_radiusStep = MetersToUnits(1.0f);

Sliding::Sliding(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Sliding) {}

Sliding::~Sliding() {}

bool Sliding::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    return previousId != Type::Sliding;
}

void Sliding::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::Sliding);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SLIDING, 10.0f);
    m_player->m_motion->SetMotionParameter(1.0f);
    m_savedRadius = m_player->m_radius;
    m_mode = MODE_SLIDE;
    m_endedFrames = 0;
    m_player->m_sound->PlaySound(9);
    StartAttack();
}

void Sliding::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Sliding);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->SetRadius(m_savedRadius);
    StopAttack();
}

void Sliding::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_START_JUMP:
        if (CanStandUp()) {
            Vector3 jumpDir(m_player->GetUp() * 2.0f - m_player->GetForward());
            jumpDir.Normalize();
            m_player->m_executer->ChangeBehavior(InitializeArgsJump(jumpDir));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_CHAOS_BLAST:
        if (!CanStandUp()) {
            m_player->m_sound->PlaySound(0);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
}

void Sliding::Update(float dt) {
    switch (m_mode) {
    case MODE_SLIDE:
        UpdateSlide(dt);
        break;
    case MODE_STAND_UP:
        UpdateStandUp(dt);
        break;
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::Jump);
    }

    Vector3 across;
    Vector3 along;
    SplitVector(&along, &across, m_player->m_velocity, m_player->m_normal);
    if (along.LengthSquared() > across.LengthSquared()) {
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
        } else {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        }
    }
}

void Sliding::UpdateSlide(float dt) {
    StepRadius(true);
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        Angle3 rot = m_player->m_rotation;
        TurnToMoveDirection(m_player, 2.0f * dt);
        m_player->m_velocity = RotateY(m_player->m_velocity, -rot.y);
        m_player->m_velocity = RotateX(m_player->m_velocity, -rot.x);
        m_player->m_velocity = RotateZ(m_player->m_velocity, -rot.z);
        m_player->m_velocity = RotateZ(m_player->m_velocity, m_player->m_rotation.z);
        m_player->m_velocity = RotateX(m_player->m_velocity, m_player->m_rotation.x);
        m_player->m_velocity = RotateY(m_player->m_velocity, m_player->m_rotation.y);
    } else {
        TurnToDirection(m_player, m_player->m_velocity, 2.0f * dt);
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_endedFrames++;
    }
    if (m_endedFrames > 0 && m_player->m_velocity.LengthSquared() < 150.0f * 150.0f) {
        if (CanStandUp()) {
            StopAttack();
            m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
            m_mode = MODE_STAND_UP;
        } else {
            m_player->m_velocity = m_player->m_velocity.Normalized() * 150.0f;
        }
    }
}

void Sliding::UpdateStandUp(float) {
    if (StepRadius(false)) {
        m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void Sliding::StartAttack() {
    m_player->m_effect->StartBelt(s_minRadius - MetersToUnits(0.01f));
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_SLIDING);
}

void Sliding::StopAttack() {
    m_player->m_effect->StopBelt();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
}

bool Sliding::StepRadius(bool lower) {
    bool reached = false;
    float radius = m_player->m_radius;
    if (lower) {
        radius -= s_radiusStep;
        if (radius <= s_minRadius) {
            radius = s_minRadius;
            reached = true;
        }
    } else {
        radius += s_radiusStep;
        if (radius >= m_savedRadius) {
            radius = m_savedRadius;
            reached = true;
        }
    }
    m_player->SetRadius(radius);
    return reached;
}

bool Sliding::CanStandUp() {
    return HasHeadroom(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}

void Sliding::PrintDebug() {}

Behavior *Sliding::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Sliding(player);
}

void Sliding::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_slidingBehaviorDesc = {Sliding::Create, Sliding::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
