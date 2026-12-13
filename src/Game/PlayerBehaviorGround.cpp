/* Player::Behavior::Ground (class name from RTTI): player ground movement behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGround.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerControlCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/SharedConstants.h"
#include "Game/SoundBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/WeaponBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

namespace Player {
namespace Behavior {

namespace {

/* Unit-converted speed thresholds (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers in
 * __sinit_PlayerBehaviorGround_cpp (USA (GUPE8P) 0x8008409C) and .ctors entry (0x804A9CBC),
 * placing these three floats in .sbss (0x805EE410..0x805EE41C) instead of folding them into
 * .sdata2. Revisit when the original startup initializer expression is identified. */
/* 0.02f * 10.0f produces IEEE-754 0x3E4CCCCC as in the original .sdata2 (a 0.2f literal rounds
 * to 0x3E4CCCCD). */
const float s_stopSpeed = UnkStartupFloat_800E2570(0.02f * 10.0f).value;
const float s_runFlagSpeed = UnkStartupFloat_800E2570(20.0f * 10.0f).value;
const float s_walkMaxSpeed = UnkStartupFloat_800E2570(3.0f * 10.0f).value;

/* Matching workaround: inline wrapper of fn_8040CE38 so m_player-> stays an out-of-line
 * operator-> call under -inline level=1 in Ground::Update (USA (GUPE8P) 0x800839B4) and
 * Ground::fn_80082FF4 (0x80083120), as in AddVector in fn_8040_vector_types.h and ScaleVector in
 * PlayerBehaviorLightDash.cpp / PlayerBehaviorElectricCircuit.cpp. Revisit when the original
 * inline helper (likely Fn8040Vector3::operator*=) is identified. */
static inline void ScaleVector(Fn8040Vector3 *v, float s) {
    fn_8040CE38(v, s);
}

} // namespace

static const char *s_name = "Ground";
/* Name inferred: 1.0f upper bound passed to fn_800704AC. */
static float s_maxRatio = 1.0f;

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
            if (m_player->field_0xA4.Test(0) && m_player->field_0xA0.Test(0)) {
                fn_80082D9C(loopCmd->m_handle);
            }
        }
        command->m_flags |= 2;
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

void Ground::fn_802EB4B8(int, const InitializeArgs &args) {
    fn_80082CC8();
    if (static_cast<const InitializeArgsGround &>(args).field_0x8) {
        m_accel = m_accelMax;
    } else {
        fn_80082C48();
    }
    m_state = 0;
    m_subState = 0;
    m_player->field_0xA8.Reset(0x1A);
    m_player->field_0xA8.Set(0);
    m_player->field_0xA8.Set(0x3E);
    m_player->field_0xA0.Set(1);
    m_player->field_0xA0.Set(3);
    m_player->field_0xA0.Set(5);
    m_player->field_0xA0.Set(6);
    m_player->field_0xA0.Set(7);
    m_player->field_0x230->fn_800AA700(true);
    m_player->field_0x230->fn_8006CB7C(1, 15.0f);
    fn_8007684C(&m_loopPath);
}

void Ground::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0);
    m_player->field_0xA8.Reset(3);
    m_player->field_0xA8.Reset(0x1A);
    m_player->field_0xA8.Reset(0x3B);
    m_player->field_0xA8.Reset(0x3E);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(3);
    m_player->field_0xA0.Reset(4);
    m_player->field_0xA0.Reset(5);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(7);
    if (m_player->field_0x230 != 0) {
        m_player->field_0x230->fn_800AA700(false);
    }
    fn_80082D4C();
    fn_800A2C98(m_player->field_0x23C);
}

void Ground::Update(float dt) {
    fn_80082CC8();
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F) && m_player->field_0x238->UnkSlot17()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon(m_player->field_0x238->fn_800813B8());
        float weight = 0.0f;
        if (weapon.get() != 0) {
            weight = weapon->fn_8005CEB0();
        }
        ScaleVector(&m_player->field_0x18, 1.0f - weight);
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

    float speedSq = fn_8040CF2C(m_player->field_0x18);
    if (speedSq > 250.0f * 250.0f) {
        m_player->field_0xA0.Set(0);
    } else {
        m_player->field_0xA0.Reset(0);
    }

    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C) && speedSq > 150.0f * 150.0f) {
        m_player->field_0xA8.Set(0x3B);
    } else {
        m_player->field_0xA8.Reset(0x3B);
    }

    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        Fn8040Vector3 edgePos;
        if (fn_80096E20(&edgePos, m_player)) {
            m_player->m_position = edgePos;
            fn_8040CE60(&m_player->field_0x18);
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(4));
        } else {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        }
    } else {
        float postSpeedSq = fn_8040CF2C(m_player->field_0x18);
        if (postSpeedSq > s_runFlagSpeed * s_runFlagSpeed) {
            m_player->field_0xA0.Set(4);
        } else {
            m_player->field_0xA0.Reset(4);
        }

        if (!m_player->field_0xA0.Test(0) &&
            fn_8040CF90(m_player->field_0x1C8, m_player->field_0xF4) < 0.42261827f) {
            m_player->field_0x18 = m_player->field_0x1C8 * 100.0f;
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        } else if (postSpeedSq < s_stopSpeed * s_stopSpeed) {
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
        }
    }
}

void Ground::fn_800831D8(float dt) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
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

    Fn8040Vector3 inputDir(m_player->field_0xB8);
    Fn8040Vector3 pathPos;
    Fn8040Vector3 pathFwd;
    Fn8040Vector3 pathUp;
    if (fn_8007646C(&m_loopPath)) {
        if (m_player->field_0xA0.Test(0) && fn_800ABBA4(&m_loopPath, m_player)) {
            fn_800ABAE8(&m_loopPath, &pathPos, &pathFwd, &pathUp);
            float mag = fn_8040CF50(inputDir);
            inputDir = fn_8040CEE8(pathFwd) * mag;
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

    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        fn_80082C48();
    } else if (fn_8040CF2C(inputDir) < 0.9f * 0.9f) {
        m_accel *= 0.9f;
        if (m_accel < m_accelMin) {
            m_accel = m_accelMin;
        }
        field_0x34 = 360.0f;
    } else {
        Fn8040Vector3 normInput(fn_8040CEE8(inputDir));
        Fn8040Vector3 forward(fn_800796DC(m_player.get()));
        Fn8040Vector3 up(fn_80079698(m_player.get()));

        float alignment;
        if (fn_8040CF90(normInput, up) > 0.0f) {
            Fn8040Vector3 projected;
            fn_8040F990(0, &projected, normInput, up);
            alignment = fn_8000A980(fn_8040CF90(forward, fn_8040CEE8(projected)));
        } else {
            alignment = fn_8000A980(fn_8040CF90(forward, normInput));
        }

        float speed = fn_8040CF50(m_player->field_0x18);
        float blend;
        if (speed < 30.0f || alignment < 0.766f) {
            blend = 0.0f;
        } else {
            blend = (alignment - 0.766f) / (1.0f - 0.766f);
        }

        float targetAccel = m_accelMin + blend * (m_accelMax - m_accelMin);
        field_0x34 = fn_80015D68(alignment);

        alignment *= alignment;
        alignment *= alignment;
        alignment *= alignment;
        float nextAccel = m_accel + alignment * (dt * ((m_accelMax - m_accelMin) / 4.0f));
        if (nextAccel > targetAccel) {
            nextAccel = targetAccel;
        }

        if (fn_8007646C(&m_loopPath)) {
            m_player->field_0x24 = inputDir * fn_8040CF50(m_player->field_0x24);
            m_player->field_0x18 = inputDir * speed;
            if (m_accel < nextAccel) {
                m_accel = nextAccel;
            }
        } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3B)) {
            inputDir = forward * fn_8040CF50(inputDir);
            if (m_accel < nextAccel) {
                m_accel = nextAccel;
            }
        } else {
            m_accel = nextAccel;
        }
    }

    AddVector(&m_player.operator->()->field_0x24, inputDir * m_accel);
    if (fn_8040CF50(m_player->field_0x24) > m_accelMax) {
        m_player->field_0x24 = fn_8040CEE8(m_player->field_0x24) * m_accelMax;
    }
    fn_80079720(m_player.get());

    if (fn_8007646C(&m_loopPath)) {
        Fn8040Vector3 toPath(pathPos - m_player->m_position);
        toPath = fn_8040CEE8(toPath) * fn_8040CF50(m_player->field_0x18) * dt * 0.1f;
        AddVector(&m_player.operator->()->m_position, toPath);
    }

    fn_8009728C(m_player, 0);

    if (fn_8007646C(&m_loopPath)) {
        if (!(inputDir.x * inputDir.x + inputDir.y * inputDir.y + inputDir.z * inputDir.z <
              0.0001f)) {
            fn_80093BA0(m_player, inputDir, 15.0f * dt);
        }
    } else {
        float speedSq = fn_8040CF2C(m_player->field_0x18);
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

    float speed = fn_8040CF50(m_player->field_0x18);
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

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        dashEffect = false;
    }

    m_player->field_0x230->fn_800AA7B8(animRate);
    if (fastRun) {
        m_player->field_0xA8.Set(3);
    } else {
        m_player->field_0xA8.Reset(3);
    }

    if (m_player->field_0x64 >= 0xE) {
        if (dashEffect) {
            fn_800A2CBC(m_player->field_0x23C);
        } else {
            fn_800A2C98(m_player->field_0x23C);
        }
    }
}

void Ground::fn_80082FF4(float dt) {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3C)) {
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

    Fn8040Vector3 inputDir(m_player->field_0xB8);
    m_accel = 2200.0f;
    m_turnRate = 15.0f;
    AddVector(&m_player.operator->()->field_0x24, inputDir * m_accel);
    fn_80079720(m_player.get());
    fn_80093BA0(m_player, fn_80093FC0(m_player), m_turnRate * dt);
    fn_8009728C(m_player, 0);

    float speed = fn_8040CF50(m_player->field_0x18);
    if (speed >= s_walkMaxSpeed) {
        ScaleVector(&m_player->field_0x18, s_walkMaxSpeed / speed);
    }

    float animRate = speed / s_walkMaxSpeed;
    if (animRate > 1.0f) {
        animRate = 1.0f;
    }
    m_player->field_0x230->fn_800AA7B8(animRate);

    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
        fn_8040CF2C(m_player->field_0x18) < s_stopSpeed * s_stopSpeed) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

void Ground::fn_80082F04(float) {
    switch (m_subState) {
    case 0: {
        m_player->field_0x240->fn_80305CA8(7);
        m_player->field_0xA8.Set(0x1A);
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
            m_player->field_0xA8.Reset(0x1A);
            m_state = 0;
            m_subState = 0;
        }
        break;
    }

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
}

int Ground::fn_80082DF0(const Fn8040Vector3 &inputDir) {
    if (fn_8007646C(&m_loopPath)) {
        return 0;
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2E)) {
        return 0;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        return 0;
    }
    if (fn_8040CF2C(m_player->field_0x18) < 200.0f * 200.0f) {
        return 0;
    }

    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    float dot = fn_8040CF90(forward, fn_8040CEE8(inputDir));
    if (dot > std::cos(90.0f * (lbl_805FAD38 / 180.0f))) {
        return 0;
    }
    return 2;
}

void Ground::fn_80082D9C(const UnkHandle_800ABCE8 &path) {
    m_player->field_0xA8.Set(0x31);
    fn_80076A58(&m_loopPath, path);
    fn_800ABAA4(&m_loopPath, false);
}

void Ground::fn_80082D4C() {
    if (fn_8007646C(&m_loopPath)) {
        m_player->field_0xA8.Reset(0x31);
        fn_8007684C(&m_loopPath);
    }
}

/* NonMatching residual: r3 and r4 are swapped when indexing lbl_804F1834[m_player->field_0x64]
 * (original loads lbl_804F1834 into r3 and m_player into r4; candidate puts m_player in r3 and
 * lbl_804F1834 in r4 because m_player is allocated first on the simplify stack; same register-only
 * tie as JumpDash::fn_802EB530 and HomingAttack::fn_802EB530). */
void Ground::fn_80082CC8() {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        m_accelMin = 1000.0f;
        m_accelMax = 3000.0f;
    } else {
        m_accelMin = 1000.0f;
        m_accelMax = 15000.0f * lbl_804F1834[m_player->field_0x64].field_0x4;
    }
}

void Ground::fn_80082C48() {
    float speed = fn_8040CF50(m_player->field_0x18);
    if (speed < 30.0f) {
        m_accel = m_accelMin;
    } else {
        float t = speed / 750.0f;
        t = fn_800704AC(t, s_maxRatio);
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
