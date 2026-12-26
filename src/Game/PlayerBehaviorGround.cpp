/* Player::Behavior::Ground (class name from RTTI): player ground movement behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGround.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SharedConstants.h"
#include "Game/SoundBase.h"
#include "Game/WeaponBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/MotionUtility.h"
#include "Game/SafeAcos.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

namespace Player {
namespace Behavior {

namespace {

/* Speed thresholds (names inferred). */
const float s_stopSpeed = MetersToUnits(0.02f);
const float s_runFlagSpeed = MetersToUnits(20.0f);
const float s_walkMaxSpeed = MetersToUnits(3.0f);

} // namespace

static const char *s_name = "Ground";

Ground::Ground(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Ground) {
    fn_80082CC8();
    m_accelRatio = m_accelMin;
    m_rotateRatio = 2.0f;
}

Ground::~Ground() {}

void Ground::OnCommand(CharCommand *command) {
    if (m_mode != 0) {
        return;
    }

    switch (command->m_type) {
    case 0x10C: {
        SetLoopPathCommand *loopCmd = dynamic_cast<SetLoopPathCommand *>(command);
        if (loopCmd != 0) {
            if (m_player->m_touchFlags.Test(PlayerTouch::Loop) &&
                m_player->m_abilities.Test(PlayerAbility::StickToGround)) {
                fn_80082D9C(loopCmd->m_path);
            }
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x124:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_PARALLEL_MOVE, 15.0f);
        break;
    case 0x125:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RUN, 15.0f);
        break;
    }
}

bool Ground::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Ground::Initialize(Type::Id, const InitializeArgs &args) {
    fn_80082CC8();
    if (static_cast<const InitializeArgsGround &>(args).m_startsAtMaxAccel) {
        m_accelRatio = m_accelMax;
    } else {
        fn_80082C48();
    }
    m_mode = 0;
    m_subState = 0;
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
    if (m_player->m_motion != 0) {
        m_player->m_motion->SetLookAtTarget(false);
    }
    fn_80082D4C();
    m_player->m_effect->StopRunJet();
}

void Ground::Update(float dt) {
    fn_80082CC8();
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) && m_player->m_weapon->UnkSlot17()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon(m_player->m_weapon->fn_800813B8());
        float weight = 0.0f;
        if (weapon.get() != 0) {
            weight = weapon->fn_8005CEB0();
        }
        m_player->field_0x18 *= 1.0f - weight;
        m_accelRatio *= 1.0f - weight;
    }

    switch (m_mode) {
    case 0:
        fn_800831D8(dt);
        break;
    case 1:
        fn_80082FF4(dt);
        break;
    case 2:
    case 3:
        fn_80082F04(dt);
        break;
    }

    float speedSq = m_player->field_0x18.LengthSquared();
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
            m_player->field_0x18.Clear();
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Ottotto));
        } else {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        }
    } else {
        float postSpeedSq = m_player->field_0x18.LengthSquared();
        if (postSpeedSq > s_runFlagSpeed * s_runFlagSpeed) {
            m_player->m_abilities.Set(PlayerAbility::Sliding);
        } else {
            m_player->m_abilities.Reset(PlayerAbility::Sliding);
        }

        if (!m_player->m_abilities.Test(PlayerAbility::StickToGround) &&
            Dot(m_player->m_normal, m_player->m_up) < 0.42261827f) {
            m_player->field_0x18 = m_player->m_normal * 100.0f;
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        } else if (postSpeedSq < s_stopSpeed * s_stopSpeed) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
        }
    }
}

void Ground::fn_800831D8(float dt) {
    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_mode = 1;
        m_subState = 0;
        fn_80082FF4(dt);
        return;
    }

    switch (m_subState) {
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_RUN, 15.0f);
        m_subState++;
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
            fn_80082D4C();
        }
    }

    int nextState = fn_80082DF0(inputDir);
    if (nextState != m_mode) {
        m_mode = nextState;
        m_subState = 0;
        fn_80082F04(dt);
        return;
    }

    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        fn_80082C48();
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
            fn_8040F990(0, &projected, normInput, up);
            alignment = fn_8000A980(Dot(forward, projected.Normalized()));
        } else {
            alignment = fn_8000A980(Dot(forward, normInput));
        }

        float speed = m_player->field_0x18.Length();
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
            m_player->field_0x24 = inputDir * m_player->field_0x24.Length();
            m_player->field_0x18 = inputDir * speed;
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

    m_player.operator->()->field_0x24 += inputDir * m_accelRatio;
    if (m_player->field_0x24.Length() > m_accelMax) {
        m_player->field_0x24 = m_player->field_0x24.Normalized() * m_accelMax;
    }
    m_player->UpdatePosition();

    if (m_loopPath.IsValid()) {
        Vector3 toPath(pathPos - m_player->m_position);
        toPath = toPath.Normalized() * m_player->field_0x18.Length() * dt * 0.1f;
        m_player.operator->()->m_position += toPath;
    }

    MoveWithCollision(m_player, 0);

    if (m_loopPath.IsValid()) {
        if (!(inputDir.x * inputDir.x + inputDir.y * inputDir.y + inputDir.z * inputDir.z <
              0.0001f)) {
            TurnToDirection(m_player, inputDir, 15.0f * dt);
        }
    } else {
        float speedSq = m_player->field_0x18.LengthSquared();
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

    float speed = m_player->field_0x18.Length();
    bool fastRun = false;
    bool runJet = false;
    float animRate;
    if (speed < 12.5f) {
        animRate = speed / 12.5f;
    } else if (speed < 30.0f) {
        animRate = (speed - 12.5f) / 17.5f;
        animRate += 1.0f;
    } else if (speed < 100.0f) {
        animRate = (speed - 30.0f) / 70.0f;
        animRate += 2.0f;
    } else if (speed < 720.0f) {
        runJet = true;
        fastRun = true;
        animRate = (speed - 100.0f) / 620.0f;
        animRate += 3.0f;
    } else {
        animRate = 4.0f;
        runJet = true;
        fastRun = true;
    }

    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        runJet = false;
    }

    m_player->m_motion->SetMotionParameter(animRate);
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

void Ground::fn_80082FF4(float dt) {
    if (!m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_mode = 0;
        m_subState = 0;
        fn_800831D8(dt);
        return;
    }

    switch (m_subState) {
    case 0:
        m_player->m_motion->SetMotion(PlayerMotion::STATE_PARALLEL_MOVE, 15.0f);
        m_subState++;
        break;
    }

    Vector3 inputDir(m_player->m_inputVector);
    m_accelRatio = 2200.0f;
    m_rotateRatio = 15.0f;
    m_player.operator->()->field_0x24 += inputDir * m_accelRatio;
    m_player->UpdatePosition();
    TurnToDirection(m_player, GetCameraForward(m_player), m_rotateRatio * dt);
    MoveWithCollision(m_player, 0);

    float speed = m_player->field_0x18.Length();
    if (speed >= s_walkMaxSpeed) {
        m_player->field_0x18 *= s_walkMaxSpeed / speed;
    }

    float animRate = speed / s_walkMaxSpeed;
    if (animRate > 1.0f) {
        animRate = 1.0f;
    }
    m_player->m_motion->SetMotionParameter(animRate);

    if (!m_player->m_status.Test(PlayerStatus::HasInput) &&
        m_player->field_0x18.LengthSquared() < s_stopSpeed * s_stopSpeed) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void Ground::fn_80082F04(float) {
    switch (m_subState) {
    case 0: {
        m_player->m_sound->PlaySound(7);
        m_player->m_status.Set(PlayerStatus::Brake);
        PlayerMotion *motion = m_player->m_motion;
        PlayerMotion::State motionState = PlayerMotion::STATE_BRAKE_2;
        if (m_mode == 2) {
            motionState = PlayerMotion::STATE_BRAKE;
        }
        motion->SetMotion(motionState, 0.0f);
        m_subState++;
        break;
    }
    case 1:
        if (IsMotionEnd(m_player)) {
            m_player->m_status.Reset(PlayerStatus::Brake);
            m_mode = 0;
            m_subState = 0;
        }
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

int Ground::fn_80082DF0(const Vector3 &inputDir) {
    if (m_loopPath.IsValid()) {
        return 0;
    }
    if (m_player->m_status.Test(PlayerStatus::IgnoreAccel)) {
        return 0;
    }
    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        return 0;
    }
    if (m_player->field_0x18.LengthSquared() < 200.0f * 200.0f) {
        return 0;
    }

    Vector3 forward(m_player->GetForward());
    float dot = Dot(forward, inputDir.Normalized());
    if (dot > std::cos(90.0f * (lbl_805FAD38 / 180.0f))) {
        return 0;
    }
    return 2;
}

void Ground::fn_80082D9C(const Path &path) {
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_loopPath = path;
    m_loopPath.SetRotationBlend(false);
}

void Ground::fn_80082D4C() {
    if (m_loopPath.IsValid()) {
        m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
        m_loopPath.Reset();
    }
}

void Ground::fn_80082CC8() {
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        m_accelMin = 1000.0f;
        m_accelMax = 3000.0f;
    } else {
        m_accelMin = 1000.0f;
        m_accelMax = 15000.0f * lbl_804F1834[m_player->GetCharacter()].accelScale;
    }
}

void Ground::fn_80082C48() {
    float speed = m_player->field_0x18.Length();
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
