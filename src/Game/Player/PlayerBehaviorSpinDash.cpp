/* Player::Behavior::SpinDash (class name from RTTI): the player charges and dashes off as a ball.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorSpinDash.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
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
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "SpinDash";

/* The radius of the player's collision sphere while spinning, how much it changes per update, and
 * the movement per update below which the player counts as stuck (names inferred). */
static const float s_minRadius = MetersToUnits(0.2f);
static const float s_radiusStep = MetersToUnits(0.025f);
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
static const float s_stuckDist = MetersToUnits(0.05f);
#endif

/* The highest speed along the ground's normal that the player takes along when it falls (USA
 * (GUPE8P) .sdata:0x805E4484; name inferred). */
static float s_maxAirSpeed = 270.0f;

SpinDash::SpinDash(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::SpinDash) {}

SpinDash::~SpinDash() {}

bool SpinDash::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void SpinDash::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 5.0f);
    m_player->m_velocity.Clear();
    m_savedRadius = m_player->m_radius;
    m_chargeTime = 0.0f;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_stuckTimer = 0.0f;
#endif
    m_mode = MODE_CROUCH;
    m_released = false;
    m_sound = m_player->m_sound->PlayLoopSound(0xC, this);
    m_effect = m_player->m_effect->LaunchEffectAtRotation(
        &m_player->m_position, &m_player->m_rotation, COMMON_EFFECT_SPINDASH);
}

void SpinDash::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::SpinDash);
    m_player->SetRadius(m_savedRadius);
    StopAttack();
    m_sound.Stop();
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void SpinDash::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case PlayerCommand::TYPE_END_ACTION:
        m_released = true;
        m_sound.Stop();
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case PlayerCommand::TYPE_START_JUMP:
        if (!CanStandUp()) {
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case PlayerCommand::TYPE_CHAOS_BLAST:
        if (!CanStandUp()) {
            m_player->m_sound->PlaySound(0);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
}

void SpinDash::Update(float dt) {
    switch (m_mode) {
    case MODE_CROUCH:
        UpdateCrouch(dt);
        break;
    case MODE_CHARGE:
        UpdateCharge(dt);
        break;
    case MODE_DASH:
        UpdateDash(dt);
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);

    if (!m_effect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> effect = m_effect.lock();
        PlayerMotionNode *node = m_player->m_motion->GetNode(PlayerMotion::NODE_EFFECT);
        effect->SetBaseMatrix(*node->matrix);
        if (m_player->IsHidden()) {
            effect->Hide();
        } else {
            effect->Show();
        }
    }

    if (m_mode == MODE_DASH) {
        Vector3 across;
        Vector3 along;
        SplitVector(&along, &across, m_player->m_velocity, m_player->m_normal);
        if (along.LengthSquared() > across.LengthSquared() && CanStandUp()) {
            if (along.LengthSquared() > s_maxAirSpeed * s_maxAirSpeed) {
                along = along.Normalized() * s_maxAirSpeed;
                m_player->m_velocity = along + across;
            }
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
        if (m_player->m_status.Test(PlayerStatus::HasInput) &&
            DistanceSquared(m_player->m_position, m_player->m_previousPosition) <
                s_stuckDist * s_stuckDist) {
            m_stuckTimer += dt;
            if (m_stuckTimer >= 0.1f && CanStandUpright()) {
                StopAttack();
                m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
            }
        } else {
            m_stuckTimer = 0.0f;
        }
#endif
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::Jump);
    }
}

void SpinDash::UpdateCrouch(float) {
    if (StepRadius(true)) {
        m_mode = MODE_CHARGE;
    }
}

void SpinDash::UpdateCharge(float dt) {
    m_chargeTime += dt;
    if (m_chargeTime > 10.0f) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
        return;
#endif
    }
    TurnToMoveDirection(m_player, 2.0f * dt);
    if (m_released) {
        float charge = m_chargeTime > 1.0f ? 1.0f : m_chargeTime;
        m_player->m_status.Set(PlayerStatus::SpinDash);
        StartAttack();
        m_rollingRest = 2.0f * charge;
        m_player->m_velocity = m_player->GetForward() * (850.0f * charge + 150.0f);
        m_player->m_sound->PlaySound(0xD);
        Vibration::Start(1, m_player->GetUserID());
        m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
        m_mode = MODE_DASH;
    }
}

void SpinDash::UpdateDash(float dt) {
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        Angle3 rot = m_player->m_rotation;
        TurnToMoveDirection(m_player, 2.0f * dt);
        m_player->m_velocity = RotateY(m_player->m_velocity, -rot.y);
        m_player->m_velocity = RotateX(m_player->m_velocity, -rot.x);
        m_player->m_velocity = RotateZ(m_player->m_velocity, -rot.z);
        m_player->m_velocity = RotateZ(m_player->m_velocity, m_player->m_rotation.z);
        m_player->m_velocity = RotateX(m_player->m_velocity, m_player->m_rotation.x);
        m_player->m_velocity = RotateY(m_player->m_velocity, m_player->m_rotation.y);
        /* Matching workaround: nothing reads this copy, and the statement is inferred. The original
         * ends the branch with a call of the player pointer's operator-> whose result it does not
         * use: USA (GUPE8P) 0x8008EED0, and 0x395AC8 in the PS2 release (SLUS-21261) and 0x8008E54C
         * in the RC1 prototype (disc ID GUPP8P). A copy of the rotation leaves this call when its
         * loads are dropped, as in StoneStatue::UpdateBody (0x800DCBF4), where only y is read. A
         * call of an inline member of the player would leave the same. Revisit if the original's
         * statement is found. */
        rot = m_player->m_rotation;
    } else {
        TurnToDirection(m_player, m_player->m_velocity, 2.0f * dt);
    }

    if (Dot(m_player->m_velocity, m_player->m_normal) >= 0.0f) {
        PlayerBase *player = m_player.get();
        Vector3 proj(player->m_normal * Dot(player->m_velocity, player->m_normal));
        m_player->m_velocity -= proj;
    }

    float speedSq = m_player->m_velocity.LengthSquared();
    m_rollingRest -= dt;
    if (m_rollingRest <= 0.0f || speedSq < 150.0f * 150.0f) {
        if (IsMotionEnd(m_player) && CanStandUp()) {
            StopAttack();
            m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
        } else {
            m_player->m_velocity = m_player->m_velocity.Normalized() * 150.0f;
            m_rollingRest = 0.0f;
        }
    }
}

void SpinDash::StartAttack() {
    m_player->m_effect->StartBelt(s_minRadius - MetersToUnits(0.01f));
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_DASH);
}

void SpinDash::StopAttack() {
    m_player->m_effect->StopBelt();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
}

bool SpinDash::StepRadius(bool lower) {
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

bool SpinDash::CanStandUp() {
    return HasHeadroom(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}

#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
bool SpinDash::CanStandUpright() {
    return HasVerticalHeadroom(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}
#endif

void SpinDash::PrintDebug() {}

Behavior *SpinDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new SpinDash(player);
}

void SpinDash::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_spinDashBehaviorDesc = {SpinDash::Create, SpinDash::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
