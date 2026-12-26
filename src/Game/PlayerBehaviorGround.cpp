/* Player::Behavior::Ground (class name from RTTI): player ground movement behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGround.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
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

Ground::Ground(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x1) {
    fn_80082CC8();
    m_accel = m_accelMin;
    m_turnRate = 2.0f;
}

Ground::~Ground() {}

void Ground::fn_80072420(CharCommand *command) {
    if (m_state != 0) {
        return;
    }

    switch (command->m_type) {
    case 0x10C: {
        SetLoopPathCommand *loopCmd = dynamic_cast<SetLoopPathCommand *>(command);
        if (loopCmd != 0) {
            if (m_player->m_touchFlags.Test(PlayerTouch::Loop) &&
                m_player->m_abilities.Test(PlayerAbility::StickToGround)) {
                fn_80082D9C(loopCmd->m_handle);
            }
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x124:
        m_player->field_0x230->fn_8006CB7C(2, 15.0f);
        break;
    case 0x125:
        m_player->field_0x230->fn_8006CB7C(1, 15.0f);
        break;
    }
}

bool Ground::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void Ground::Initialize(int, const InitializeArgs &args) {
    fn_80082CC8();
    if (static_cast<const InitializeArgsGround &>(args).field_0x8) {
        m_accel = m_accelMax;
    } else {
        fn_80082C48();
    }
    m_state = 0;
    m_subState = 0;
    m_player->m_status.Reset(PlayerStatus::Brake);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->field_0x230->fn_800AA700(true);
    m_player->field_0x230->fn_8006CB7C(1, 15.0f);
    fn_8007684C(&m_loopPath);
}

void Ground::fn_802EB454(int) {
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
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_800AA700(false);
    }
    fn_80082D4C();
    fn_800A2C98(m_player->field_0x23C);
}

void Ground::Update(float dt) {
    fn_80082CC8();
    if (m_player->m_status.Test(PlayerStatus::HasWeapon) && m_player->field_0x238->UnkSlot17()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon(m_player->field_0x238->fn_800813B8());
        float weight = 0.0f;
        if (weapon.get() != 0) {
            weight = weapon->fn_8005CEB0();
        }
        m_player->field_0x18 *= 1.0f - weight;
        m_accel *= 1.0f - weight;
    }

    switch (m_state) {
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
        if (fn_80096E20(&edgePos, m_player)) {
            m_player->m_position = edgePos;
            m_player->field_0x18.Clear();
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(4));
        } else {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        }
    } else {
        float postSpeedSq = m_player->field_0x18.LengthSquared();
        if (postSpeedSq > s_runFlagSpeed * s_runFlagSpeed) {
            m_player->m_abilities.Set(PlayerAbility::Sliding);
        } else {
            m_player->m_abilities.Reset(PlayerAbility::Sliding);
        }

        if (!m_player->m_abilities.Test(PlayerAbility::StickToGround) &&
            Dot(m_player->field_0x1C8, m_player->field_0xF4) < 0.42261827f) {
            m_player->field_0x18 = m_player->field_0x1C8 * 100.0f;
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        } else if (postSpeedSq < s_stopSpeed * s_stopSpeed) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
        }
    }
}

void Ground::fn_800831D8(float dt) {
    if (m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_state = 1;
        m_subState = 0;
        fn_80082FF4(dt);
        return;
    }

    switch (m_subState) {
    case 0:
        m_player->field_0x230->fn_8006CB7C(1, 15.0f);
        m_subState++;
        break;
    }

    Vector3 inputDir(m_player->field_0xB8);
    Vector3 pathPos;
    Vector3 pathFwd;
    Vector3 pathUp;
    if (fn_8007646C(&m_loopPath)) {
        if (m_player->m_abilities.Test(PlayerAbility::StickToGround) &&
            fn_800ABBA4(&m_loopPath, m_player)) {
            fn_800ABAE8(&m_loopPath, &pathPos, &pathFwd, &pathUp);
            float mag = inputDir.Length();
            inputDir = pathFwd.Normalized() * mag;
        } else {
            fn_80082D4C();
        }
    }

    int nextState = fn_80082DF0(inputDir);
    if (nextState != m_state) {
        m_state = nextState;
        m_subState = 0;
        fn_80082F04(dt);
        return;
    }

    if (!m_player->m_status.Test(PlayerStatus::HasInput)) {
        fn_80082C48();
    } else if (inputDir.LengthSquared() < 0.9f * 0.9f) {
        m_accel *= 0.9f;
        if (m_accel < m_accelMin) {
            m_accel = m_accelMin;
        }
        m_inputDifference = 360.0f;
    } else {
        Vector3 normInput(inputDir.Normalized());
        Vector3 forward(m_player->fn_800796DC());
        Vector3 up(m_player->fn_80079698());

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
        float nextAccel = m_accel + alignment * (dt * ((m_accelMax - m_accelMin) / 4.0f));
        if (nextAccel > targetAccel) {
            nextAccel = targetAccel;
        }

        if (fn_8007646C(&m_loopPath)) {
            m_player->field_0x24 = inputDir * m_player->field_0x24.Length();
            m_player->field_0x18 = inputDir * speed;
            if (m_accel < nextAccel) {
                m_accel = nextAccel;
            }
        } else if (m_player->m_status.Test(PlayerStatus::HighSpeed)) {
            inputDir = forward * inputDir.Length();
            if (m_accel < nextAccel) {
                m_accel = nextAccel;
            }
        } else {
            m_accel = nextAccel;
        }
    }

    m_player.operator->()->field_0x24 += inputDir * m_accel;
    if (m_player->field_0x24.Length() > m_accelMax) {
        m_player->field_0x24 = m_player->field_0x24.Normalized() * m_accelMax;
    }
    m_player->fn_80079720();

    if (fn_8007646C(&m_loopPath)) {
        Vector3 toPath(pathPos - m_player->m_position);
        toPath = toPath.Normalized() * m_player->field_0x18.Length() * dt * 0.1f;
        m_player.operator->()->m_position += toPath;
    }

    fn_8009728C(m_player, 0);

    if (fn_8007646C(&m_loopPath)) {
        if (!(inputDir.x * inputDir.x + inputDir.y * inputDir.y + inputDir.z * inputDir.z <
              0.0001f)) {
            fn_80093BA0(m_player, inputDir, 15.0f * dt);
        }
    } else {
        float speedSq = m_player->field_0x18.LengthSquared();
        if (speedSq <= 150.0f * 150.0f) {
            m_turnRate = 15.0f;
        } else if (speedSq > 300.0f * 300.0f) {
            m_turnRate = 2.0f;
        } else {
            float speed = std::sqrt(speedSq);
            m_turnRate = 2.0f + 13.0f * ((speed - 300.0f) / -150.0f);
        }
        fn_80093AF8(m_player, m_turnRate * dt);
    }

    float speed = m_player->field_0x18.Length();
    bool fastRun = false;
    bool dashEffect = false;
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
        dashEffect = true;
        fastRun = true;
        animRate = (speed - 100.0f) / 620.0f;
        animRate += 3.0f;
    } else {
        animRate = 4.0f;
        dashEffect = true;
        fastRun = true;
    }

    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        dashEffect = false;
    }

    m_player->field_0x230->fn_800AA7B8(animRate);
    if (fastRun) {
        m_player->m_status.Set(PlayerStatus::FastRun);
    } else {
        m_player->m_status.Reset(PlayerStatus::FastRun);
    }

    if (m_player->m_character >= CHARACTER_SHADOW) {
        if (dashEffect) {
            fn_800A2CBC(m_player->field_0x23C);
        } else {
            fn_800A2C98(m_player->field_0x23C);
        }
    }
}

void Ground::fn_80082FF4(float dt) {
    if (!m_player->m_status.Test(PlayerStatus::ParallelMove)) {
        m_state = 0;
        m_subState = 0;
        fn_800831D8(dt);
        return;
    }

    switch (m_subState) {
    case 0:
        m_player->field_0x230->fn_8006CB7C(2, 15.0f);
        m_subState++;
        break;
    }

    Vector3 inputDir(m_player->field_0xB8);
    m_accel = 2200.0f;
    m_turnRate = 15.0f;
    m_player.operator->()->field_0x24 += inputDir * m_accel;
    m_player->fn_80079720();
    fn_80093BA0(m_player, fn_80093FC0(m_player), m_turnRate * dt);
    fn_8009728C(m_player, 0);

    float speed = m_player->field_0x18.Length();
    if (speed >= s_walkMaxSpeed) {
        m_player->field_0x18 *= s_walkMaxSpeed / speed;
    }

    float animRate = speed / s_walkMaxSpeed;
    if (animRate > 1.0f) {
        animRate = 1.0f;
    }
    m_player->field_0x230->fn_800AA7B8(animRate);

    if (!m_player->m_status.Test(PlayerStatus::HasInput) &&
        m_player->field_0x18.LengthSquared() < s_stopSpeed * s_stopSpeed) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

void Ground::fn_80082F04(float) {
    switch (m_subState) {
    case 0: {
        m_player->field_0x240->PlaySound(7);
        m_player->m_status.Set(PlayerStatus::Brake);
        PlayerMotion *motion = m_player->field_0x230;
        int motionId = 10;
        if (m_state == 2) {
            motionId = 9;
        }
        motion->fn_8006CB7C(motionId, 0.0f);
        m_subState++;
        break;
    }
    case 1:
        if (fn_800A9E1C(m_player)) {
            m_player->m_status.Reset(PlayerStatus::Brake);
            m_state = 0;
            m_subState = 0;
        }
        break;
    }

    m_player->fn_80079720();
    fn_8009728C(m_player, 0);
}

int Ground::fn_80082DF0(const Vector3 &inputDir) {
    if (fn_8007646C(&m_loopPath)) {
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

    Vector3 forward(m_player->fn_800796DC());
    float dot = Dot(forward, inputDir.Normalized());
    if (dot > std::cos(90.0f * (lbl_805FAD38 / 180.0f))) {
        return 0;
    }
    return 2;
}

void Ground::fn_80082D9C(const UnkHandle_800ABCE8 &path) {
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    fn_80076A58(&m_loopPath, path);
    fn_800ABAA4(&m_loopPath, false);
}

void Ground::fn_80082D4C() {
    if (fn_8007646C(&m_loopPath)) {
        m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
        fn_8007684C(&m_loopPath);
    }
}

void Ground::fn_80082CC8() {
    if (m_player->m_status.Test(PlayerStatus::HoldObject)) {
        m_accelMin = 1000.0f;
        m_accelMax = 3000.0f;
    } else {
        m_accelMin = 1000.0f;
        m_accelMax = 15000.0f * lbl_804F1834[m_player->GetCharacter()].field_0x4;
    }
}

void Ground::fn_80082C48() {
    float speed = m_player->field_0x18.Length();
    if (speed < 30.0f) {
        m_accel = m_accelMin;
    } else {
        float t = speed / 750.0f;
        t = Min(t, 1.0f);
        m_accel = m_accelMin + t * (m_accelMax - m_accelMin);
    }
}

Behavior *Ground::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Ground(player);
}

void Ground::fn_80082BFC(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0000 = {
    Player::Behavior::Ground::Create, Player::Behavior::Ground::fn_80082BFC, 0};
