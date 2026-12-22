/* Player movement, orientation, and ground-probe helpers (USA (GUPE8P) 0x800930AC..0x80094088).
 * Definitions are ordered in reverse address order for MWCC -inline deferred. */
#include "Game/CameraModeUser.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040C874.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <cmath>
#include <dolphin/types.h>

using Sonicteam::System::Geometry::Line;

namespace {

/* Static damping / threshold floats in .sdata (0x805E4580..0x805E459C). */
float lbl_805E4580 = 3.0f;
float lbl_805E4584 = 1.0f;
float lbl_805E4588 = 10.0f;
float lbl_805E458C = 20.0f;
float lbl_805E4590 = 1.0f;
float lbl_805E4594 = 30.0f;
float lbl_805E4598 = 10.0f;
float lbl_805E459C = 0.2f;

/* Startup-initialized floats in .sbss (0x805EE500..0x805EE504).
 * Matching workaround: UnkStartupFloat_800E2570 produces the __sinit store from .sdata2 into
 * .sbss, as in PlayerAttack.cpp and PlayerTargetBase.cpp. */
UnkStartupFloat_800E2570 lbl_805EE500(15.0f);
UnkStartupFloat_800E2570 lbl_805EE504(100.0f);

} // namespace

extern "C" {

void fn_80094070(void) {}

Fn8040Vector3 fn_80093FC0(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (player->field_0x54 != -1) {
        UnkManager_80009548 *mgr = UnkManager_80009548::Instance();
        Fn8040Vector3 dir = fn_80093F74(mgr, player->field_0x54);
        fn_8040CE74(&dir);
        Fn8040Vector3 right = fn_8040CFB8(player->field_0x1C8, dir);
        return fn_8040CEE8(fn_8040CFB8(right, player->field_0x1C8));
    }
    return fn_800796DC(player.get());
}

Fn8040Vector3 fn_80093F74(UnkManager_80009548 *manager, int index) {
    return fn_8000A3BC(&fn_8000D0F0(manager, index)->field_0x9C);
}

Fn8040Vector3 fn_80093DD0(const boost::shared_ptr<Player::PlayerBase> &player,
                          const Fn8040Vector3 &vector) {
    UnkManager_80009548 *mgr = UnkManager_80009548::Instance();
    s32 camIdx = player->field_0x54;
    if (camIdx == -1) {
        camIdx = 0;
    }
    if (player->field_0x5C == 2) {
        camIdx = 0;
    }
    Fn8040Vector3 dir = fn_80093F74(mgr, camIdx);
    fn_8040CE74(&dir);
    if (fn_8000A950(fn_8040CF2C(dir))) {
        dir = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    }
    float angle;
    if (player->field_0xA0.Test(0)) {
        Fn8040Matrix34 inv = fn_8040BEF8(&player->field_0x1E4);
        dir = fn_8040B67C(inv, dir);
        float offset = 180.0f * (lbl_805FAD38 / 180.0f);
        angle = fn_80016260(dir.x, dir.z) - offset;
    } else {
        Fn8040Matrix34 inv = fn_8040BEF8(&player->field_0x11C);
        dir = fn_8040B67C(inv, dir);
        float offset = 180.0f * (lbl_805FAD38 / 180.0f);
        angle = fn_80016260(dir.x, dir.z) - offset;
    }
    return fn_8040D0AC(vector, angle);
}

UnkRotation3 fn_80093D34(const boost::shared_ptr<Player::PlayerBase> &player,
                         const Fn8040Vector3 &arg1, const Fn8040Vector3 &arg2) {
    Fn8040Matrix34 inv = fn_8040BEF8(&player->field_0x11C);
    Fn8040Vector3 localA = fn_8040B67C(inv, arg1);
    Fn8040Vector3 localB = fn_8040B67C(inv, arg2);
    return fn_8040F364(localA, localB);
}

int fn_80093C60(const boost::shared_ptr<Player::PlayerBase> &player,
                const Fn8040Vector3 *direction) {
    Fn8040Vector3 forward = fn_800796DC(player.get());
    if (fn_8040CF90(forward, *direction) > 0.707f) {
        return 0;
    }
    if (fn_8040CF90(forward, *direction) < -0.707f) {
        return 3;
    }
    Fn8040Vector3 right = fn_8040CEE8(fn_8040CFB8(forward, player->field_0x1C8));
    if (fn_8040CF90(*direction, right) > 0.0f) {
        return 1;
    }
    return 2;
}

void fn_80093BA0(const boost::shared_ptr<Player::PlayerBase> &player,
                 const Fn8040Vector3 &direction, float rate) {
    Fn8040Vector3 localDir = fn_8040B67C(fn_8040BEF8(&player->field_0x1E4), direction);
    float pitch;
    float yaw;
    fn_8003B9E8(localDir, &pitch, &yaw);
    float offset = 180.0f * (lbl_805FAD38 / 180.0f);
    yaw += offset;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    player->m_rotation.y = fn_8040F314(player->m_rotation.y, yaw, rate);
}

void fn_80093AF8(const boost::shared_ptr<Player::PlayerBase> &player, float rate) {
    Fn8040Vector3 dir;
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x1B)) {
        dir = player->field_0xB8;
    } else {
        fn_8040F990(NULL, &dir, player->field_0x18, player->field_0x1C8);
        if (fn_8040CF2C(dir) < lbl_805E4598 * lbl_805E4598) {
            return;
        }
    }
    fn_80093BA0(player, dir, rate);
}

void fn_800938CC(Fn8040Vector3 *position, Fn8040Vector3 *velocity,
                 const Fn8040Vector3 *acceleration, float damping, float dt) {
    if (damping <= 0.0f) {
        *position = (*position + *velocity * dt) + ((*acceleration * dt) * dt) * 0.5f;
        *velocity = *velocity + *acceleration * dt;
    } else {
        float decay = 1.0f / static_cast<float>(std::pow(2.7182817f, damping * dt));
        float invDamping = 1.0f / damping;
        *position =
            (*position + (*acceleration * invDamping) * dt) +
            (((*velocity * damping - *acceleration) * invDamping) * invDamping) * (1.0f - decay);
        *velocity = *acceleration * invDamping + (*velocity - *acceleration * invDamping) * decay;
    }
}

} // extern "C"

UnkObject_800938C8::UnkObject_800938C8() {}

UnkObject_800938C8::~UnkObject_800938C8() {}

extern "C" {

void fn_80093728(Fn8040Vector3 *position, Fn8040Vector3 *velocity,
                 const Fn8040Vector3 *acceleration, const Fn8040Vector3 &up,
                 const UnkBitFlagArray<3> *flags, float dt) {
    if (fn_8006CD78(flags->field_0x0, 7) || fn_8006CD78(flags->field_0x0, 9)) {
        fn_800938CC(position, velocity, acceleration, lbl_805E4590, dt);
    } else if (fn_8006CD78(flags->field_0x0, 2)) {
        fn_800938CC(position, velocity, acceleration, lbl_805E458C, dt);
    } else if (fn_8006CD78(flags->field_0x0, 0x1D)) {
        fn_800938CC(position, velocity, acceleration, lbl_805E4588, dt);
    } else {
        Fn8040Vector3 velPerp;
        Fn8040Vector3 velPara;
        Fn8040Vector3 accPerp;
        Fn8040Vector3 accPara;
        fn_8040F990(&velPara, &velPerp, *velocity, up);
        fn_8040F990(&accPara, &accPerp, *acceleration, up);
        fn_800938CC(position, &velPerp, &accPerp, lbl_805E4580, dt);
        fn_800938CC(position, &velPara, &accPara, lbl_805E4584, dt);
        *velocity = velPerp + velPara;
    }
}

void fn_800936F4(const boost::shared_ptr<Player::PlayerBase> &player, float dt) {
    fn_80093728(&player->m_position, &player->field_0x18, &player->field_0x24, player->field_0xF4,
                &player->field_0xA8, dt);
}

} // extern "C"

UnkPlayerRecord_800A2FC8::UnkPlayerRecord_800A2FC8() {
    fn_8040CE60(&field_0x0);
    field_0xC = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    field_0x18 = 0;
    field_0x1C = 0;
    field_0x20 = 10000000.0f;
    field_0x24 = false;
}

extern "C" {

void fn_800935B4(UnkPlayerRecord_800A2FC8 *record, const Fn8040Vector3 &position,
                 const Fn8040Vector3 &direction, UnkContainer_80097D98 *ignored) {
    Line seg(position, position + direction);
    float dist = fn_800979E8(boost::shared_ptr<Player::PlayerBase>(), &record->field_0x0,
                             &record->field_0xC, NULL, &record->field_0x18, &record->field_0x1C,
                             &seg, ignored, 0x1A93, 0x40000, 0xC);
    if (dist < 0.0f) {
        record->field_0x24 = false;
        record->field_0x20 = 10000000.0f;
    } else {
        record->field_0x24 = true;
        record->field_0x20 = dist;
    }
}

Fn8040Vector4 fn_800934FC(const Fn8040Vector3 &vector) {
    Fn8040Vector3 axis;
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    Fn8040Vector3 dir = fn_8040CEE8(vector);
    axis = fn_8040CFB8(up, dir);
    if (fn_8004962C(&axis)) {
        axis.Set(1.0f, 0.0f, 0.0f);
    } else {
        fn_8040CE74(&axis);
    }
    return fn_8040C874(&axis, fn_80015D68(fn_8040CF90(up, dir)));
}

void fn_8009339C(const boost::shared_ptr<Player::PlayerBase> &player, const Fn8040Vector3 *vec) {
    player->field_0x1C8 = *vec;
    player->field_0x1D4 = fn_800934FC(player->field_0x1C8);
    player->field_0x1E4 = fn_8040B228(player->field_0x1D4);
    float angle = fn_80015D68(fn_8040CF90(player->field_0x17C, player->field_0x1C8));
    float t = (15.0f * (lbl_805FAD38 / 180.0f)) / angle;
    t = Min(t, lbl_805E459C);
    player->field_0x188 = fn_8040C3EC(&player->field_0x188, &player->field_0x1D4, t);
    player->field_0x198 = fn_8040B228(player->field_0x188);
    /* Matching workaround: binding fn_8040B67C's return value to a const reference before
     * assigning player->field_0x17C prevents pass-1 CSE from hoisting player.px across
     * fn_8040B67C into r31 (which otherwise reuses r31 for both fn_8040C958 calls below). */
    const Fn8040Vector3 &up = fn_8040B67C(player->field_0x198, Fn8040Vector3(0.0f, 1.0f, 0.0f));
    player->field_0x17C = up;
    fn_8040C958(&player->field_0x188);
    fn_8040C958(&player->field_0x1D4);
}

bool fn_8009330C(const boost::shared_ptr<Player::PlayerBase> &player) {
    bool result = false;
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x1B)) {
        float dot = fn_8040CF90(player->field_0xE8, player->field_0x1C8);
        if (dot > std::cos(lbl_805E4594 * (lbl_805FAD38 / 180.0f))) {
            result = true;
        }
    }
    return result;
}

void fn_800932B4(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (fn_8009330C(player)) {
        player->field_0xF4 = player->field_0x1C8;
    } else {
        player->field_0xF4 = player->field_0xE8;
    }
}

float fn_8009325C(const boost::shared_ptr<Player::PlayerBase> &player) {
    UnkPlayerRecord_800A2FC8 *record = player->field_0x278;
    float factor;
    if (record->field_0x24) {
        factor =
            fn_8000A980(fn_8040CF90(player->field_0x18, record->field_0xC)) / lbl_805EE504.value;
    } else {
        factor = 0.0f;
    }
    return lbl_805EE500.value * factor;
}

Fn8040Vector3 fn_80093230(const Fn8040Vector3 *vector, float factor) {
    return fn_8040CDA8(vector, factor);
}

Fn8040Vector3 fn_800930AC(const Fn8040Vector3 &arg0, const Fn8040Vector3 &arg1,
                          const Fn8040Vector3 &arg2, float t) {
    Fn8040Vector3 para;
    Fn8040Vector3 perp;
    Fn8040Vector3 up = fn_80016284(fn_8040CEE8(arg2));
    float gravityLen = fn_8040CF50(arg2);
    fn_8040F990(&para, &perp, arg1 - arg0, up);
    Fn8040Vector3 v0 = fn_8040CDA8(&up, 0.5f * gravityLen + fn_8040CF90(para, up));
    return (arg0 + perp * t) + (v0 * t + (fn_80093230(&arg2, 0.5f) * t) * t);
}

} // extern "C"
