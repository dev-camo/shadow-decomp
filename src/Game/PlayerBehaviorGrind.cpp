/* Player::Behavior::Grind (class name from RTTI): player rail-grinding behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorGrind.h"
#include "Game/AngleConversion.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/WeaponBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

/* Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers in
 * .sbss (USA (GUPE8P) 0x805EE3F4..0x805EE3FC) and __sinit_PlayerBehaviorGrind_cpp (0x80082BE0)
 * from the unknown original initializer expression. Names are inferred from their uses. */
static const float s_enterRadius = UnkStartupFloat_800E2570(9.0f).value;
static const float s_switchSearchDist = UnkStartupFloat_800E2570(30.0f).value;
static const float s_switchSearchRadius = UnkStartupFloat_800E2570(10.0f).value;

static const char *s_name = "Grind";

/* Matching workaround: inline wrapper of fn_8040CDA8 so m_player->field_0x18 = ScaleVec(...)
 * evaluates the scaled temporary before loading m_player (matching fn_802EB4B8 and Update).
 * Revisit when the original inline vector-scale helper is identified. */
static inline Fn8040Vector3 ScaleVec(const Fn8040Vector3 &v, float s) {
    return fn_8040CDA8(&v, s);
}

/* Matching workaround: inline wrapper of fn_80079628 accepting const Fn8040Vector3 & so
 * Grind::fn_80081788 can pass a temporary expression without taking the address of an rvalue
 * while preserving the exact temporary stack slots. Revisit if fn_80079628's signature changes
 * to const reference across callers. */
static inline Fn8040Vector3 RotateOffset(PlayerBase *player, const Fn8040Vector3 &offset) {
    return fn_80079628(player, &offset);
}

/* Rotates from toward to by at most half the angle between them (capped at maxAngle), or returns
 * to directly when from and to are nearly collinear. */
static Fn8040Vector3 fn_800829E8(const Fn8040Vector3 &from, const Fn8040Vector3 &to,
                                 float maxAngle) {
    Fn8040Vector3 axis;
    axis = fn_8040CFB8(from, to);
    if (axis.x * axis.x + axis.y * axis.y + axis.z * axis.z < 0.0001f) {
        return to;
    }
    float angle = fn_8040F8FC(&from, &to);
    if (angle > maxAngle) {
        angle = maxAngle;
    }
    Fn8040Matrix34 rot = fn_8040FD8C(fn_8040CEE8(axis), 0.5f * angle);
    return fn_8040B67C(rot, from);
}

Grind::Grind(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x11) {}

Grind::~Grind() {}

bool Grind::fn_802EB530(int, const InitializeArgs &args) {
    const InitializeArgsGrind &grindArgs = dynamic_cast<const InitializeArgsGrind &>(args);
    Fn8040Vector3 railPos;
    Fn8040Vector3 railForward;
    Fn8040Vector3 railUp;
    fn_800ABAE8(const_cast<UnkHandle_800ABCE8 *>(&grindArgs.m_handle), &railPos, &railForward,
                &railUp);

    Fn8040Vector3 toRail(railPos - m_player->m_position);
    if (fn_8040CF90(railUp, toRail) >= 0.0f) {
        UnkPlayerRecord_80078CEC *prev = fn_80078CEC(m_player.get(), 1);
        Fn8040Vector3 prevToRail(railPos - prev->field_0xC);
        if (fn_8040CF90(railUp, prevToRail) >= 0.0f) {
            return false;
        }
    }

    if (fn_8040CF90(m_player->field_0x18, railUp) > 0.01f) {
        return false;
    }

    return !(fn_8040CF2C(toRail) > s_enterRadius * s_enterRadius);
}

void Grind::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsGrind &grindArgs = static_cast<const InitializeArgsGrind &>(args);
    fn_80076A58(&m_rail, grindArgs.m_handle);
    fn_800ABAA4(&m_rail, true);
    m_speed = fn_8040CF50(m_player->field_0x18);
    m_flags.Clear();
    m_flags.Set(0);
    fn_8040CE60(&m_offset);
    m_up = fn_80079698(m_player.get());
    fn_800ABAE8(&m_rail, 0, &m_forward, 0);
    m_player->field_0x18 = ScaleVec(m_forward, m_speed);
    m_player->field_0xA8.Set(8);
    m_player->field_0xA8.Set(0x31);
    m_player->field_0xA0.Set(1);
    m_player->field_0xA0.Set(6);
    m_player->field_0xA0.Set(7);
    m_player->field_0xA8.Set(0x38);
    m_player->field_0xA8.Set(0x40);
    m_player->field_0xA8.Set(0x42);
    m_player->field_0x230->fn_8006CB7C(0x15, 10.0f);
    m_player->field_0x230->fn_800AA7B8(1.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&Grind::fn_800816F0, this, _1)));
    m_state = 0;
    m_player->field_0x230->fn_800AA700(true);
    fn_800A2C70(m_player->field_0x23C);
}

void Grind::fn_802EB454(int) {
    m_player->field_0xA8.Reset(8);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA0.Reset(6);
    m_player->field_0xA0.Reset(7);
    m_player->field_0xA8.Reset(0x31);
    m_player->field_0xA8.Reset(0x38);
    m_player->field_0xA8.Reset(0x40);
    m_player->field_0xA8.Reset(0x42);
    m_player->field_0xA8.Set(0x32);
    fn_8007684C(&m_rail);
    float zero = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zero;
    m_player->m_rotation.z = zero;
    fn_8007AFE8(&m_player->field_0x74);
    m_player->field_0x230->fn_800AA700(false);
    fn_800A2C4C(m_player->field_0x23C);
}

void Grind::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x102:
        m_flags.Set(5);
        command->m_flags |= 2;
        break;
    case 0x104:
        m_flags.Set(2);
        command->m_flags |= 2;
        break;
    case 0x106:
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
            m_flags.Set(3);
        }
        command->m_flags |= 2;
        break;
    case 0x11E:
        m_flags.Set(4);
        command->m_flags |= 2;
        break;
    case 2:
    case 0x121:
        command->m_flags |= 2;
        break;
    case 3:
        if (fn_8007646C(&m_rail)) {
            SetAngleCommand *angleCmd = static_cast<SetAngleCommand *>(command);
            m_player->m_rotation = angleCmd->m_angles;
            fn_800ABB80(&m_rail);
            fn_800ABAE8(&m_rail, 0, &m_forward, 0);
        }
        command->m_flags |= 2;
        break;
    case 4:
        m_speed = 0.0f;
        command->m_flags |= 2;
        break;
    case 5: {
        SetVelocityCommand *velCmd = static_cast<SetVelocityCommand *>(command);
        m_speed = fn_8040CF50(velCmd->m_velocity);
        command->m_flags |= 2;
        break;
    }
    }
}

void Grind::Update(float dt) {
    if (!fn_8007646C(&m_rail) || !fn_800ABB14(&m_rail, dt * m_speed)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        fn_8009728C(m_player, 0);
        return;
    }

    bool spark = false;
    switch (m_state) {
    case 0:
        m_player->field_0x230->fn_8006CB7C(0x15, 10.0f);
        m_state = 1;
        /* fall through */
    case 1:
        if (fn_800ABB48(&m_rail) == 3) {
            m_player->fn_801DC980(new DamageCommand(1.0f, 4));
        }
        spark = true;
        if (m_flags.Test(1)) {
            m_state = 2;
            fn_800ABAE8(&m_rail, 0, &m_forward, &m_up);
        } else if (m_flags.Test(2)) {
            if (fn_80081080()) {
                break;
            }
            Fn8040Vector3 jumpUp;
            if (fn_8007646C(&m_rail)) {
                fn_800ABAE8(&m_rail, 0, 0, &jumpUp);
            } else {
                jumpUp = fn_80079698(m_player.get());
            }
            fn_8040F990(&m_player->field_0x18, 0, m_player->field_0x18, m_forward);
            m_player->field_0x22C->fn_800A7F14(InitializeArgsJump(jumpUp));
            return;
        } else if (m_flags.Test(3)) {
            if (fn_80081080()) {
                break;
            }
            m_flags.Flip(0);
            m_speed += 50.0f;
        } else if (m_flags.Test(5)) {
            m_flags.Reset(5);
            if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
                switch (m_player->field_0x238->UnkSlot6()) {
                case 5:
                    m_player->field_0x230->fn_8006CB7C(0x20, 2.0f);
                    m_flags.Reset(6);
                    m_flags.Set(8);
                    m_state = 5;
                    break;
                }
            }
        } else if (m_flags.Test(4)) {
            m_flags.Reset(4);
            m_player->field_0x230->fn_8006CB7C(0x17, 0.0f);
            m_player->field_0xA8.Reset(0x3D);
            m_state = 4;
            break;
        }
        fn_8008156C(dt);
        fn_8008121C(dt);
        if (m_flags.Test(0)) {
            m_player->field_0x230->fn_800AA7B8(1.0f);
        } else {
            m_player->field_0x230->fn_800AA7B8(-1.0f);
        }
        break;
    case 2:
        fn_8008156C(dt);
        if (!m_flags.Test(1)) {
            m_state = 0;
            fn_8040CE60(&m_offset);
        }
        break;
    case 3:
        fn_800813D8(dt);
        break;
    case 4:
        fn_8008156C(dt);
        if (m_flags.Test(7)) {
            fn_800B7BCC(m_player);
            m_flags.Reset(7);
        }
        if (fn_800A9E1C(m_player)) {
            fn_800B7BCC(m_player);
            m_state = 0;
        }
        break;
    case 5:
        spark = true;
        if (fn_800A9E1C(m_player)) {
            m_state = 0;
        }
        if (m_flags.Test(8) && !fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
            m_flags.Reset(8);
            m_state = 0;
        } else if (m_flags.Test(6)) {
            if (!m_flags.Test(5)) {
                m_state = 0;
            }
            m_flags.Reset(5);
            m_flags.Reset(6);
        }
        fn_8008156C(dt);
        break;
    }

    fn_8009728C(m_player, 0);
    m_player->field_0xA8.Reset(2);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = ScaleVec(m_forward, m_speed);
    }
    m_flags.Reset(1);
    m_flags.Reset(2);
    m_flags.Reset(3);
    fn_800A2C28(m_player->field_0x23C, spark);
}

UnkHandle_800ABCE8 Grind::fn_80081788(int *outDir) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        Fn8040Vector3 localDir;
        switch (fn_80093C60(m_player, &m_player->field_0xB8)) {
        case 1:
            localDir = Fn8040Vector3(1.0f, 0.0f, 0.0f);
            if (outDir != 0) {
                *outDir = 1;
            }
            break;
        case 2:
            localDir = Fn8040Vector3(-1.0f, 0.0f, 0.0f);
            if (outDir != 0) {
                *outDir = 2;
            }
            break;
        default:
            return UnkHandle_800ABCE8();
        }

        Fn8040Vector3 probePos(
            m_player->m_position +
            RotateOffset(m_player.get(),
                         ScaleVec(Fn8040Vector3(0.0f, -1.0f, 0.0f), m_player->field_0x274) +
                             ScaleVec(localDir, s_switchSearchDist)));
        UnkHandle_800ABCE8 candidate;
        int railType = fn_800ABC0C(&candidate, m_player, probePos, fn_800796DC(m_player.get()),
                                   s_switchSearchRadius, false);
        if (railType == 2 || railType == 3) {
            return candidate;
        }
    }
    return UnkHandle_800ABCE8();
}

void Grind::fn_800816F0(MotionEventArgs &args) {
    switch (args.field_0x0) {
    case 0xD003:
        m_flags.Set(1);
        break;
    case 0x5000:
        switch (*static_cast<int *>(args.field_0x4)) {
        case 1:
            m_flags.Set(6);
            break;
        case 3:
            m_flags.Set(7);
            break;
        }
        break;
    }
}

void Grind::fn_8008156C(float dt) {
    Fn8040Vector3 railPos;
    Fn8040Vector3 railForward;
    Fn8040Vector3 railUp;
    fn_800ABAE8(&m_rail, &railPos, &railForward, &railUp);
    AddVector(&m_offset, m_player->field_0xC4);
    if (m_state != 2) {
        float maxAngle = dt * DegreesToRadians(360.0f);
        m_up = fn_800829E8(m_up, railUp, maxAngle);
        m_forward = fn_800829E8(m_forward, railForward, maxAngle);
        Fn8040Vector3 side(fn_8040CFB8(m_forward, m_up));
        fn_8040CE74(&m_up);
        m_forward = fn_8040CEE8(fn_8040CFB8(m_up, side));
    }
    AddVector(&railPos, m_up * m_player->fn_8007E514());
    m_player->m_position = railPos + m_offset;
    m_player->m_rotation = fn_8040F364(m_forward, m_up);
}

void Grind::fn_800813D8(float dt) {
    Fn8040Vector3 railPos;
    Fn8040Vector3 railUp;
    fn_800ABAE8(&m_rail, &railPos, &m_forward, &railUp);
    AddVector(&m_switchStartPos, railPos - m_switchTargetPos);
    m_switchTargetPos = railPos;

    const float duration = 0.47f;
    float nextTimer = m_switchTimer + dt;
    if (nextTimer > duration) {
        m_player->field_0x230->fn_8006CB7C(0x15, 10.0f);
        if (m_flags.Test(0)) {
            m_player->field_0x230->fn_800AA7B8(1.0f);
        } else {
            m_player->field_0x230->fn_800AA7B8(-1.0f);
        }
        m_state = 0;
    } else {
        m_switchTimer = nextTimer;
        float t = m_switchTimer / duration;
        railPos = fn_800930AC(m_switchStartPos, railPos, ScaleVec(m_player->field_0xF4, -80.0f), t);
    }

    m_player->m_position = railPos + ScaleVec(m_up, m_player->field_0x274);
    m_player->m_rotation = fn_8040F364(m_forward, m_up);
}

void Grind::fn_8008121C(float dt) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F) && m_player->field_0x238->UnkSlot17()) {
        boost::shared_ptr<Weapon::WeaponBase> weapon = m_player->field_0x238->fn_800813B8();
        float drag = 0.0f;
        if (weapon.get() != 0) {
            drag = weapon->fn_8005CEB0();
        }
        m_speed *= 1.0f - drag;
    }
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x2E)) {
        float slope = fn_8040CF90(m_player->field_0xF4, m_forward);
        if (slope >= 0.0f) {
            m_speed -= dt * (100.0f * slope);
        } else {
            m_speed -= dt * (40.0f * slope);
        }
        if (m_speed > 360.0f) {
            m_speed -= 100.0f * dt;
            m_speed = m_speed > 360.0f ? m_speed : 360.0f;
        }
        m_speed = m_speed > 10.0f ? m_speed : 10.0f;
    }
}

bool Grind::fn_80081080() {
    int dir;
    UnkHandle_800ABCE8 nextRail = fn_80081788(&dir);
    if (fn_8007646C(&nextRail)) {
        fn_800ABAE8(&m_rail, &m_switchStartPos, 0, 0);
        fn_80076A58(&m_rail, nextRail);
        fn_800ABAE8(&m_rail, &m_switchTargetPos, 0, 0);
        m_state = 3;
        m_switchTimer = 0.0f;
        m_player->field_0x230->fn_8006CB7C(0x16, 2.0f);
        float rate = (dir == 1) ? 1.0f : -1.0f;
        m_flags.Set(0);
        m_player->field_0x230->fn_800AA7B8(rate);
        return true;
    }
    return false;
}

void Grind::fn_80076CA4() {}

Behavior *Grind::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Grind(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_80081030(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFF64 = {Player::Behavior::Grind::Create,
                                                                   fn_80081030, 0};
