/* Player::Behavior::Jump (class name from RTTI): the player jumps. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorJump.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerUtility.h"
#include "Game/SoundBase.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"

namespace {

/* How each character jumps, by its number (USA (GUPE8P) 0x804B0558; names inferred). */
struct JumpParam {
    /* 0x0 */ float initialSpeed;
    /* 0x4 */ float holdAccel; /* the acceleration while the button is held */
    /* 0x8 */ bool canSpin;    /* the character rolls up into the spinning ball */
};

const JumpParam s_jumpParams[20] = {
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {75.0f, 0.0f, false},   {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
    {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true}, {100.0f, 270.0f, true},
};

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "Jump";

Jump::Jump(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Jump) {}

Jump::~Jump() {}

void Jump::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0x105:
        m_flags.Reset(FLAG_HOLD);
        m_restTime = 0.0f;
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

bool Jump::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Jump::Initialize(Type::Id previousId, const InitializeArgs &args) {
    const InitializeArgsJump *jumpArgs = dynamic_cast<const InitializeArgsJump *>(&args);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::Jump);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_mode = MODE_START;
    if (jumpArgs->m_direction.x * jumpArgs->m_direction.x +
            jumpArgs->m_direction.y * jumpArgs->m_direction.y +
            jumpArgs->m_direction.z * jumpArgs->m_direction.z <
        0.0001f) {
        m_jumpDir = m_player->GetUp();
    } else {
        m_jumpDir = jumpArgs->m_direction;
    }
    m_flags.Clear();
    m_flags.Set(FLAG_AIR_CONTROL);
    m_flags.Set(FLAG_SPIN);
    m_restTime = 0.75f;
    m_flags.Set(FLAG_HOLD);
    if (m_player->m_status.Test(PlayerStatus::HasInput) &&
        m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_flags.Reset(FLAG_AIR_CONTROL);
        m_flags.Reset(FLAG_SPIN);
        m_player->m_status.Set(PlayerStatus::KeepTargetPosition);
        m_restTime = 0.0f;
        m_flags.Reset(FLAG_HOLD);
        Vector3 moveDirection;
        fn_8040F990(0, &moveDirection, m_player->field_0x18, m_player->m_up);
        moveDirection.Normalize();
        switch (GetRelativeDirection(m_player, moveDirection)) {
        case DIRECTION_FRONT:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP, 2.0f);
            m_flags.Set(FLAG_SPIN);
            break;
        case DIRECTION_BACK:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_DIRECTIONAL_JUMP, 2.0f);
            break;
        case DIRECTION_RIGHT:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_DIRECTIONAL_JUMP, 2.0f);
            break;
        case DIRECTION_LEFT:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_DIRECTIONAL_JUMP, 2.0f);
            break;
        }
        m_jumpDir = moveDirection + m_player->m_up * 1.0f;
        m_jumpDir.Normalize();
        m_flags.Set(FLAG_KEEP_FACING);
        /* The original stores the direction of the camera first and overwrites it at once. */
        m_facing = GetCameraForward(m_player);
        m_facing = m_player->GetForward();
        m_player->m_sound->PlaySound(2);
        fn_8040F990(0, &m_player->field_0x18, m_player->field_0x18, m_jumpDir);
        m_player->field_0x18 += m_jumpDir * 200.0f;
    } else if (previousId == Type::DarkSpin) {
        m_flags.Reset(FLAG_AIR_CONTROL);
        m_flags.Set(FLAG_SPIN);
        m_restTime = 0.0f;
        m_flags.Reset(FLAG_HOLD);
        m_player->field_0x18 = m_jumpDir * s_jumpParams[m_player->GetCharacter()].initialSpeed;
    } else if (previousId == Type::Sliding) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_DIRECTIONAL_JUMP, 2.0f);
        m_player->field_0x18.Clear();
        m_player->field_0x18 += m_jumpDir * 200.0f;
        m_flags.Reset(FLAG_AIR_CONTROL);
        m_flags.Reset(FLAG_SPIN);
        m_restTime = 0.0f;
        m_flags.Reset(FLAG_HOLD);
        m_player->m_sound->PlaySound(2);
    } else if (previousId == Type::DriveVehicle) {
        m_flags.Reset(FLAG_AIR_CONTROL);
        m_flags.Set(FLAG_SPIN);
        m_restTime = 0.0f;
        m_flags.Reset(FLAG_HOLD);
        m_flags.Set(FLAG_NO_COLLISION);
        m_player->m_status.Set(PlayerStatus::NoCollision);
        if (jumpArgs->m_direction.x * jumpArgs->m_direction.x +
                jumpArgs->m_direction.y * jumpArgs->m_direction.y +
                jumpArgs->m_direction.z * jumpArgs->m_direction.z <
            0.0001f) {
            m_jumpDir = m_player->m_worldUp;
        }
        m_player->field_0x18 = m_jumpDir * s_jumpParams[m_player->GetCharacter()].initialSpeed;
        m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP, 2.0f);
    } else {
        Vector3 along;
        Vector3 across;
        fn_8040F990(&along, &across, m_jumpDir.Normalized(), m_player->m_up);
        m_player->m_abilities.Set(PlayerAbility::HomingAttack);
        if (along.LengthSquared() > across.LengthSquared()) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP, 2.0f);
        } else {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP_DASH, 2.0f);
            m_flags.Reset(FLAG_SPIN);
            m_flags.Set(FLAG_FACE_MOVEMENT);
            m_player->m_status.Set(PlayerStatus::KeepRotation);
        }
        m_player->m_sound->PlaySound(1);
        fn_8040F990(0, &m_player->field_0x18, m_player->field_0x18, m_jumpDir);
        m_player->field_0x18 += m_jumpDir * s_jumpParams[m_player->GetCharacter()].initialSpeed;
    }
    Vector3 rideVelocity(m_player->GetRideVelocity());
    if (Dot(rideVelocity, m_player->field_0x18) >= 0.0f) {
        m_player->m_position += rideVelocity * *m_player->GetField0x60();
        m_player->field_0x18 += rideVelocity;
    }
    m_noLandFrames = 10;
    if (!s_jumpParams[m_player->GetCharacter()].canSpin) {
        m_flags.Reset(FLAG_SPIN);
    }
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_JUMP);
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        m_restTime = 0.0f;
        m_flags.Reset(FLAG_HOLD);
        m_flags.Reset(FLAG_SPIN);
        m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    }
    if (m_player->m_status.Test(PlayerStatus::UseWeapon)) {
        m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    }
}

void Jump::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Jump);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::HomingAttack);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::NoCollision);
    m_player->m_status.Reset(PlayerStatus::KeepTargetPosition);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    boost::weak_ptr< ::Effect::System::EffectElement> &effect =
        m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_JUMP];
    if (!effect.expired()) {
        effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
    }
}

void Jump::Update(float dt) {
    if (m_player->m_abilities.Test(PlayerAbility::UseWeapon) &&
        !m_player->m_status.Test(PlayerStatus::UseWeapon)) {
        m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    }
    if (m_flags.Test(FLAG_HOLD) && m_restTime >= 0.0f) {
        m_restTime -= dt;
        m_player->field_0x24 += m_jumpDir * s_jumpParams[m_player->GetCharacter()].holdAccel;
    }
    switch (m_mode) {
    case MODE_START:
        m_mode = MODE_LIFT_OFF;
        break;
    case MODE_LIFT_OFF:
        if (m_flags.Test(FLAG_SPIN) && IsMotionEnd(m_player)) {
            StartSpin();
            m_flags.Reset(FLAG_SPIN);
            m_mode = MODE_HOLD;
        }
        /* fall through */
    case MODE_HOLD:
        if (m_restTime <= 0.0f) {
            m_flags.Reset(FLAG_HOLD);
            if (m_flags.Test(FLAG_SPIN)) {
                StartSpin();
            }
            m_mode = MODE_RISE;
        }
        break;
    case MODE_RISE:
        if (IsPlayerFalling(m_player)) {
            m_mode++;
            if (m_flags.Test(FLAG_FACE_MOVEMENT)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
                return;
            }
        }
        break;
    case MODE_FALL:
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    if (m_flags.Test(FLAG_NO_COLLISION) && IsPlayerFalling(m_player)) {
        m_flags.Reset(FLAG_NO_COLLISION);
        m_player->m_status.Reset(PlayerStatus::NoCollision);
    }
    if (m_flags.Test(FLAG_AIR_CONTROL)) {
        float inputAccel = m_player->m_status.Test(PlayerStatus::HoldObject) ? 110.0f : 220.0f;
        m_player->field_0x24 += m_player->m_inputVector * inputAccel;
        if (m_player->m_status.Test(PlayerStatus::HasInput)) {
            TurnToMoveDirection(m_player, 6.5f * dt);
        }
    }
    if (m_flags.Test(FLAG_KEEP_FACING)) {
        TurnToDirection(m_player, m_facing, 6.5f * dt);
    }
    m_player->UpdatePosition();
    if (!m_flags.Test(FLAG_NO_COLLISION)) {
        MoveWithCollision(m_player, 0);
    }
    if (m_player->m_status.Test(PlayerStatus::OnGround) && m_noLandFrames == 0) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Landing));
        return;
    }
    --m_noLandFrames;
    m_noLandFrames = Max(m_noLandFrames, 0);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    if (m_flags.Test(FLAG_FACE_MOVEMENT)) {
        Vector3 localDir(m_player->m_upMatrix.Inverse() * -m_player->field_0x18);
        Vector2 angles = fn_8040F664(localDir);
        m_player->m_rotation.x = angles.x;
        if (fn_8000A980(Dot(localDir.Normalized(), m_player->m_worldUp)) < 0.998f) {
            m_player->m_rotation.y = angles.y;
        }
        m_player->m_rotation.z = 0.0f;
    }
}

void Jump::StartSpin() {
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 2.0f);
        boost::weak_ptr< ::Effect::System::EffectElement> &effect =
            m_player->m_motion->m_effects[PlayerMotion::EFFECT_SLOT_JUMP];
        if (effect.expired()) {
            effect = m_player->m_effect->LaunchEffectFollowingNode(
                PlayerMotion::NODE_EFFECT, lbl_804F1834[m_player->GetCharacter()].jumpEffectId);
        }
    }
}

void Jump::PrintDebug() {}

Behavior *Jump::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Jump(player);
}

void Jump::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_jumpBehaviorDesc = {Jump::Create, Jump::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
