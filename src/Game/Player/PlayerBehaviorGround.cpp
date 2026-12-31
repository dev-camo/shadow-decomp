/* Player::Behavior::Ground (class name from RTTI): the player walks, runs and brakes on the ground.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorGround.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBehaviorLanding.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Player/SoundBase.h"
#include "Game/Weapon/WeaponBase.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Common/CharacterTable.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace Player {
namespace Behavior {

namespace {

/* Speeds per second (names inferred): below the first one the player stops, above the second one it
 * can slide, and the third one is the highest of the parallel move. */
const float s_stopSpeed = MetersToUnits(0.02f);
const float s_slidingMinSpeed = MetersToUnits(20.0f);
const float s_parallelMoveMaxSpeed = MetersToUnits(3.0f);

} // namespace

static const char *s_name = "Ground";

Ground::Ground(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Ground) {
    UpdateAccelLimits();
    m_accelRatio = m_accelMin;
    m_rotateRatio = 2.0f;
}

Ground::~Ground() {}

void Ground::OnCommand(CharCommand *command) {
    if (m_mode != MODE_RUN) {
        return;
    }

    switch (command->m_type) {
    case PlayerCommand::TYPE_SET_LOOP_PATH: {
        SetLoopPathCommand *loopCmd = dynamic_cast<SetLoopPathCommand *>(command);
        if (loopCmd) {
            if (m_player->m_touchFlags.Test(PlayerTouch::Loop) &&
                m_player->m_abilities.Test(PlayerAbility::StickToGround)) {
                EnterLoopPath(loopCmd->m_path);
            }
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case PlayerCommand::TYPE_START_PARALLEL_MOVE:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_PARALLEL_MOVE, 15.0f);
        break;
    case PlayerCommand::TYPE_END_PARALLEL_MOVE:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RUN, 15.0f);
        break;
    }
}

bool Ground::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Ground::Initialize(Type::Id, const InitializeArgs &args) {
    UpdateAccelLimits();
    if (static_cast<const InitializeArgsGround &>(args).m_startsAtMaxAccel) {
        m_accelRatio = m_accelMax;
    } else {
        SetAccelFromSpeed();
    }
    m_mode = MODE_RUN;
    m_step = 0;
    m_player->m_status.Reset(PlayerStatus::Brake);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_motion->SetLookAtTarget(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_RUN, 15.0f);
    m_loopPath.Reset();
}

void Ground::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::FastRun);
    m_player->m_status.Reset(PlayerStatus::Brake);
    m_player->m_status.Reset(PlayerStatus::HighSpeed);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::Sliding);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    if (m_player->m_motion) {
        m_player->m_motion->SetLookAtTarget(false);
    }
    LeaveLoopPath();
    m_player->m_effect->StopRunJet();
}

void Ground::Update(float dt) {
    UpdateAccelLimits();
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) && m_player->m_weapon->HasFired()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon(m_player->m_weapon->GetWeapon());
        float brake = 0.0f;
        if (weapon) {
            brake = weapon->GetShootBrake();
        }
        m_player->m_velocity *= 1.0f - brake;
        m_accelRatio *= 1.0f - brake;
    }

    switch (m_mode) {
    case MODE_RUN:
        UpdateRun(dt);
        break;
    case MODE_PARALLEL_MOVE:
        UpdateParallelMove(dt);
        break;
    case MODE_BRAKE:
    case MODE_BRAKE_2:
        UpdateBrake(dt);
        break;
    }

    float speedSq = m_player->m_velocity.LengthSquared();
    if (speedSq > 250.0f * 250.0f) {
        m_player->m_abilities.Set(PlayerAbility::StickToGround);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    }

    if (!m_player->m_status.Test(PlayerStatus::ParallelMove) && speedSq > 150.0f * 150.0f) {
        m_player->m_status.Set(PlayerStatus::HighSpeed);
    } else {
        m_player->m_status.Reset(PlayerStatus::HighSpeed);
    }

    if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        Vector3 edgePos;
        if (FindCliffEdge(&edgePos, m_player)) {
            m_player->m_position = edgePos;
            m_player->m_velocity.Clear();
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Ottotto));
        } else {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        }
    } else {
        float postSpeedSq = m_player->m_velocity.LengthSquared();
        if (postSpeedSq > s_slidingMinSpeed * s_slidingMinSpeed) {
            m_player->m_abilities.Set(PlayerAbility::Sliding);
        } else {
            m_player->m_abilities.Reset(PlayerAbility::Sliding);
        }

        if (!m_player->m_abilities.Test(PlayerAbility::StickToGround) &&
            Dot(m_player->m_normal, m_player->m_up) < 0.42261827f /* cos(65 degrees) */) {
            m_player->m_velocity = m_player->m_normal * 100.0f;
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        } else if (postSpeedSq < s_stopSpeed * s_stopSpeed) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        }
    }
}

void Ground::UpdateRun(float dt) {
    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_mode = MODE_PARALLEL_MOVE;
        m_step = 0;
        UpdateParallelMove(dt);
        return;
    }

    switch (m_step) {
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RUN, 15.0f);
        m_step++;
        break;
    }

    Vector3 inputDir(m_player->m_inputVector);
    Vector3 pathPos;
    Vector3 pathFwd;
    Vector3 pathUp;
    if (m_loopPath.IsValid()) {
        if (m_player->m_abilities.Test(PlayerAbility::StickToGround) &&
            m_loopPath.MoveToPlayer(m_player)) {
            m_loopPath.GetTransform(&pathPos, &pathFwd, &pathUp);
            float mag = inputDir.Length();
            inputDir = pathFwd.Normalized() * mag;
        } else {
            LeaveLoopPath();
        }
    }

    Mode nextMode = GetNextMode(inputDir);
    if (nextMode != m_mode) {
        m_mode = nextMode;
        m_step = 0;
        UpdateBrake(dt);
        return;
    }

    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        SetAccelFromSpeed();
    } else if (inputDir.LengthSquared() < 0.9f * 0.9f) {
        m_accelRatio *= 0.9f;
        if (m_accelRatio < m_accelMin) {
            m_accelRatio = m_accelMin;
        }
        m_inputDifference = 360.0f;
    } else {
        Vector3 normInput(inputDir.Normalized());
        Vector3 forward(m_player->GetForward());
        Vector3 up(m_player->GetUp());

        float alignment;
        if (Dot(normInput, up) > 0.0f) {
            Vector3 projected;
            SplitVector(0, &projected, normInput, up);
            alignment = std::fabs(Dot(forward, projected.Normalized()));
        } else {
            alignment = std::fabs(Dot(forward, normInput));
        }

        float speed = m_player->m_velocity.Length();
        float blend;
        if (speed < 30.0f || alignment < 0.766f) {
            blend = 0.0f;
        } else {
            blend = (alignment - 0.766f) / (1.0f - 0.766f);
        }

        float targetAccel = m_accelMin + blend * (m_accelMax - m_accelMin);
        m_inputDifference = SafeAcos(alignment);

        alignment *= alignment;
        alignment *= alignment;
        alignment *= alignment;
        float nextAccel = m_accelRatio + alignment * (dt * ((m_accelMax - m_accelMin) / 4.0f));
        if (nextAccel > targetAccel) {
            nextAccel = targetAccel;
        }

        if (m_loopPath.IsValid()) {
            m_player->m_acceleration = inputDir * m_player->m_acceleration.Length();
            m_player->m_velocity = inputDir * speed;
            if (m_accelRatio < nextAccel) {
                m_accelRatio = nextAccel;
            }
        } else if (m_player->m_status.Test(PlayerStatus::HighSpeed)) {
            inputDir = forward * inputDir.Length();
            if (m_accelRatio < nextAccel) {
                m_accelRatio = nextAccel;
            }
        } else {
            m_accelRatio = nextAccel;
        }
    }

    m_player->m_acceleration += inputDir * m_accelRatio;
    if (m_player->m_acceleration.Length() > m_accelMax) {
        m_player->m_acceleration = m_player->m_acceleration.Normalized() * m_accelMax;
    }
    m_player->UpdatePosition();

    if (m_loopPath.IsValid()) {
        Vector3 toPath(pathPos - m_player->m_position);
        toPath = toPath.Normalized() * m_player->m_velocity.Length() * dt * 0.1f;
        m_player->m_position += toPath;
    }

    MoveWithCollision(m_player, 0);

    if (m_loopPath.IsValid()) {
        if (!IsNearZero(inputDir)) {
            TurnToDirection(m_player, inputDir, 15.0f * dt);
        }
    } else {
        float speedSq = m_player->m_velocity.LengthSquared();
        if (speedSq <= 150.0f * 150.0f) {
            m_rotateRatio = 15.0f;
        } else if (speedSq > 300.0f * 300.0f) {
            m_rotateRatio = 2.0f;
        } else {
            float speed = std::sqrt(speedSq);
            m_rotateRatio = 2.0f + 13.0f * ((speed - 300.0f) / -150.0f);
        }
        TurnToMoveDirection(m_player, m_rotateRatio * dt);
    }

    float speed = m_player->m_velocity.Length();
    bool fastRun = false;
    bool runJet = false;
    float motionParameter;
    if (speed < 12.5f) {
        motionParameter = speed / 12.5f;
    } else if (speed < 30.0f) {
        motionParameter = (speed - 12.5f) / 17.5f;
        motionParameter += 1.0f;
    } else if (speed < 100.0f) {
        motionParameter = (speed - 30.0f) / 70.0f;
        motionParameter += 2.0f;
    } else if (speed < 720.0f) {
        runJet = true;
        fastRun = true;
        motionParameter = (speed - 100.0f) / 620.0f;
        motionParameter += 3.0f;
    } else {
        motionParameter = 4.0f;
        runJet = true;
        fastRun = true;
    }

    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        runJet = false;
    }

    m_player->m_motion->SetMotionParameter(motionParameter);
    if (fastRun) {
        m_player->m_status.Set(PlayerStatus::FastRun);
    } else {
        m_player->m_status.Reset(PlayerStatus::FastRun);
    }

    if (m_player->m_character >= CHARACTER_SHADOW) {
        if (runJet) {
            m_player->m_effect->StartRunJet();
        } else {
            m_player->m_effect->StopRunJet();
        }
    }
}

void Ground::UpdateParallelMove(float dt) {
    if (!m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_mode = MODE_RUN;
        m_step = 0;
        UpdateRun(dt);
        return;
    }

    switch (m_step) {
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_PARALLEL_MOVE, 15.0f);
        m_step++;
        break;
    }

    Vector3 inputDir(m_player->m_inputVector);
    m_accelRatio = 2200.0f;
    m_rotateRatio = 15.0f;
    m_player->m_acceleration += inputDir * m_accelRatio;
    m_player->UpdatePosition();
    TurnToDirection(m_player, GetCameraForward(m_player), m_rotateRatio * dt);
    MoveWithCollision(m_player, 0);

    float speed = m_player->m_velocity.Length();
    if (speed >= s_parallelMoveMaxSpeed) {
        m_player->m_velocity *= s_parallelMoveMaxSpeed / speed;
    }

    float motionParameter = speed / s_parallelMoveMaxSpeed;
    if (motionParameter > 1.0f) {
        motionParameter = 1.0f;
    }
    m_player->m_motion->SetMotionParameter(motionParameter);

    if (!m_player->m_status.Test(PlayerStatus::HasInput) &&
        m_player->m_velocity.LengthSquared() < s_stopSpeed * s_stopSpeed) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void Ground::UpdateBrake(float) {
    switch (m_step) {
    case 0: {
        m_player->m_sound->PlaySound(7);
        m_player->m_status.Set(PlayerStatus::Brake);
        PlayerMotion *motion = m_player->m_motion;
        PlayerMotion::State motionState = PlayerMotion::STATE_BRAKE_2;
        if (m_mode == MODE_BRAKE) {
            motionState = PlayerMotion::STATE_BRAKE;
        }
        motion->SetMotion(motionState, 0.0f);
        m_step++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_player)) {
            m_player->m_status.Reset(PlayerStatus::Brake);
            m_mode = MODE_RUN;
            m_step = 0;
        }
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

Ground::Mode Ground::GetNextMode(const Vector3 &inputDirection) {
    if (m_loopPath.IsValid()) {
        return MODE_RUN;
    }
    if (m_player->m_status.Test(PlayerStatus::IgnoreAccel)) {
        return MODE_RUN;
    }
    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        return MODE_RUN;
    }
    if (m_player->m_velocity.LengthSquared() < 200.0f * 200.0f) {
        return MODE_RUN;
    }

    Vector3 forward(m_player->GetForward());
    float dot = Dot(forward, inputDirection.Normalized());
    if (dot > std::cos(90.0f * (g_pi / 180.0f))) {
        return MODE_RUN;
    }
    return MODE_BRAKE;
}

void Ground::EnterLoopPath(const Path &path) {
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_loopPath = path;
    m_loopPath.SetRotationBlend(false);
}

void Ground::LeaveLoopPath() {
    if (m_loopPath.IsValid()) {
        m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
        m_loopPath.Reset();
    }
}

void Ground::UpdateAccelLimits() {
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        m_accelMin = 1000.0f;
        m_accelMax = 3000.0f;
    } else {
        m_accelMin = 1000.0f;
        m_accelMax = 15000.0f * g_characterTable[m_player->GetCharacter()].accelScale;
    }
}

void Ground::SetAccelFromSpeed() {
    float speed = m_player->m_velocity.Length();
    if (speed < 30.0f) {
        m_accelRatio = m_accelMin;
    } else {
        float t = speed / 750.0f;
        t = Min(t, 1.0f);
        m_accelRatio = m_accelMin + t * (m_accelMax - m_accelMin);
    }
}

Behavior *Ground::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Ground(player);
}

void Ground::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_groundBehaviorDesc = {Ground::Create, Ground::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
