/* Weapon::Bullet::Cannon (class name from RTTI; USA (GUPE8P) 0x800524C4..0x800544A8). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* Matching workaround: include order and data-only headers are load-bearing for this object.
 * CharaColliBaseCharInfo.h and TNumEdit.h emit the RTTI records for CharaColliBase,
 * CharaColliBaseCharInfo, TNumEdit, TNumEditFloat, TNumEditInt and TNumEditHex;
 * UnkSoundList_801D3CC8.h and EffectManagerPJS.h emit the two Singleton::s_instance records in
 * .sbss. Dropping any of them, moving BulletCannon.h first, or swapping the two singleton headers
 * changes the object. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/BulletCannon.h"
#include "Game/BulletCannonBomb.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/HealingUnit.h"
#include "Game/UnkAttackList_8005A8C0.h"
#include "Game/UnkSoundList_801D3CC8.h"
#include "Game/EffectManagerPJS.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Ballistic tuning constants (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores. */
static const float s_maxDistance = UnkStartupFloat_800E2570(1000.0f).value;
static float s_speedFast = UnkStartupFloat_800E2570(450.0f).value;
static float s_speedSlow = UnkStartupFloat_800E2570(300.0f).value;
static const float s_gravity = UnkStartupFloat_800E2570(-33.0f).value;
static float s_trajectoryStep = 0.125f;

/* Per-kind cannon parameters (struct and field names inferred from USA (GUPE8P)
 * 0x8051D880..0x8051D8EC). */
struct CannonParams {
    /* 0x00 */ float attackPower;
    /* 0x04 */ float range;
    /* 0x08 */ int effectId;
};
CHECK_SIZEOF(CannonParams, 0xC);

/* Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores for range. */
static CannonParams s_cannonParams[9] = {
    {4.0f, UnkStartupFloat_800E2570(200.0f).value, 0x111},
    {8.0f, UnkStartupFloat_800E2570(300.0f).value, 0x10D},
    {16.0f, UnkStartupFloat_800E2570(300.0f).value, 0x11F},
    {4.0f, UnkStartupFloat_800E2570(200.0f).value, 0x130},
    {8.0f, UnkStartupFloat_800E2570(200.0f).value, 0x130},
    {8.0f, UnkStartupFloat_800E2570(300.0f).value, 0x188},
    {99.0f, UnkStartupFloat_800E2570(9990.0f).value, 0x188},
    {0.0f, UnkStartupFloat_800E2570(300.0f).value, 0x1FD},
    {0.0f, UnkStartupFloat_800E2570(300.0f).value, 0x1FD},
};

/* Matching workaround: defined inline here so the weak copy lands on-demand after Cannon::OnHit
 * (USA (GUPE8P) 0x80053164), while other callers see only the class specialization declaration in
 * UnkSoundManager_80053164.h and call it out of line without emitting extra copies. Those callers
 * use the inline function without its definition (C++03 7.1.2/4), relying on BulletCannon.o's copy,
 * so a port must make the definition visible. Revisit if the original header/singleton form is
 * recovered. */
namespace Sonicteam {
namespace System {
inline UnkSoundManager_80053164 *
Singleton<UnkSoundManager_80053164, CreateStatic<UnkSoundManager_80053164> >::Instance() {
    if (s_instance == 0) {
        s_instance = CreateStatic<UnkSoundManager_80053164>::Create();
    }
    return s_instance;
}
} // namespace System
} // namespace Sonicteam

namespace Weapon {
namespace Bullet {

Cannon::Cannon(const UnkParams_80051D10 &params, int kind, float speed)
    : BulletBase(params), m_kind(kind) {
    m_motion = InitMotion(params, speed);
    m_range = s_cannonParams[m_kind].range;
    m_attack = fn_8005A300(params.field_0x34, params.m_owner,
                           AttackCallback(boost::bind(&Cannon::OnAttackCallback0, this, _1)),
                           AttackCallback(boost::bind(&Cannon::OnAttackCallback1, this, _1)),
                           s_cannonParams[m_kind].attackPower);
    UnkResult_80051B58 hit(fn_8005B1F8(params, field_0x34, m_attack));
    if (hit.field_0x34 != 0) {
        m_motion.position = hit.field_0x0;
        OnHit(hit);
        delete this;
        return;
    }
    StartEffect();
}

Cannon::~Cannon() {
    if (m_attack.get() != 0) {
        m_attack.reset();
    }
    StopEffect();
}

void Cannon::Update(float dt) {
    UnkBulletMotion_80052390 next(AdvanceMotion(m_motion, dt));
    m_distance += fn_8040D1B4(&next.position, &m_motion.position);
    UnkResult_80051B58 hit(fn_8005AFE4(field_0x34, &m_motion.position, &next.position, m_attack));
    if (hit.field_0x34 != 0) {
        m_motion = next;
        OnHit(hit);
        delete this;
        return;
    }
    m_motion = next;
    UpdateEffect();
    if (m_distance >= s_maxDistance) {
        delete this;
    }
}

UnkBulletMotion_80052390 Cannon::InitMotion(const UnkParams_80051D10 &params, float speed) {
    Fn8040Vector3 vel;
    vel = fn_8040CEE8(params.field_0x1C) * speed;
    return UnkBulletMotion_80052390(
        params.field_0x10, vel, UnkRotation3(fn_8040F760(fn_80016284(params.field_0x1C)), 0.0f));
}

} // namespace Bullet
} // namespace Weapon

UnkBulletMotion_80052390::UnkBulletMotion_80052390(const Fn8040Vector3 &pos,
                                                   const Fn8040Vector3 &vel,
                                                   const UnkRotation3 &rot)
    : position(pos), velocity(vel), rotation(rot) {}

namespace Weapon {
namespace Bullet {

UnkBulletMotion_80052390 Cannon::AdvanceMotion(const UnkBulletMotion_80052390 &motion, float dt) {
    Fn8040Vector3 gravity(0.0f, s_gravity, 0.0f);
    Fn8040Vector3 nextPos(motion.position + motion.velocity * dt + gravity * 0.5f * dt * dt);
    Fn8040Vector3 nextVel(motion.velocity + gravity * dt);
    return UnkBulletMotion_80052390(nextPos, nextVel,
                                    UnkRotation3(fn_8040F760(fn_80016284(nextVel)), 0.0f));
}

void Cannon::OnAttackCallback0(AttackCallbackParam &param) {
    param.field_0x34 = fn_8040CEE8(m_motion.velocity);
    param.field_0x4C = fn_8040CF50(m_motion.velocity);
    if (0.0f == param.field_0x50) {
        UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.field_0x58);
        result->field_0x34 = 1;
        param.field_0x30 = 1;
    }
}

void Cannon::OnAttackCallback1(AttackCallbackParam &param) {
    m_attack->fn_800532F8(param.field_0x8);
    UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.field_0x58);
    result->field_0x38 = param.field_0x54;
    switch (param.field_0x54) {
    case 1:
    case 3:
    case 5:
        result->field_0x34 = 1;
        break;
    case 0:
    case 2:
    case 4:
    case 6:
    case 7:
    case 8:
        break;
    }
}

void Cannon::OnHit(const UnkResult_80051B58 &hit) {
    boost::shared_ptr<CharaColliAttack> prevAttack;
    switch (hit.field_0x38) {
    case 1:
    case 3:
        prevAttack = m_attack;
        break;
    default:
        break;
    }
    switch (m_kind) {
    case 7:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0xE02E, &hit.field_0x0, 0, 1);
        fn_80107060(m_owner, &hit.field_0x0, 0);
        break;
    case 8:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0xE02E, &hit.field_0x0, 0, 1);
        fn_80107060(m_owner, &hit.field_0x0, 1);
        break;
    default:
        CannonBomb::Create(this, m_kind, prevAttack);
        break;
    }
}

void Cannon::StartEffect() {
    int effectId = s_cannonParams[m_kind].effectId;
    if (effectId >= 0) {
        m_effect = fn_8005E32C(m_motion.position, m_motion.velocity, effectId, m_owner);
    }
    UpdateEffect();
}

void Cannon::StopEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        m_effect.reset();
    }
}

void Cannon::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        fn_80425E4C(effect.get(), &m_motion.position);
        Fn8040Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        fn_80425D94(effect.get(), rot);
    }
}

} // namespace Bullet
} // namespace Weapon

extern "C" {
void fn_80052BC0();
void fn_80052BBC();
void fn_80052BB8();
void fn_80052BB4();
void fn_80052BB0();
void fn_80052BAC();
void fn_80052B64(const UnkParams_80051D10 *params);
void fn_80052B1C(const UnkParams_80051D10 *params);
void fn_80052AD4(const UnkParams_80051D10 *params);
void fn_80052A8C(const UnkParams_80051D10 *params);
void fn_80052A44(const UnkParams_80051D10 *params);
void fn_800529FC(const UnkParams_80051D10 *params);
void fn_800529B4(const UnkParams_80051D10 *params);
void fn_8005296C(const UnkParams_80051D10 *params);
UnkResult_80051B58 fn_800525DC(const UnkParams_80051D10 *params, float time);
UnkResult_80051B58 fn_800525A4(const UnkParams_80051D10 *params, float time);
UnkResult_80051B58 fn_8005256C(const UnkParams_80051D10 *params, float time);
UnkResult_80051B58 fn_80052534(const UnkParams_80051D10 *params, float time);
UnkResult_80051B58 fn_800524FC(const UnkParams_80051D10 *params, float time);
UnkResult_80051B58 fn_800524C4(const UnkParams_80051D10 *params, float time);
}

/* Bullet table entries for Weapon::Bullet::Cannon variants (names inferred; three of the address
 * placeholders collide with unrelated GUPP8P .data labels).
 * Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores for field_0x10. */
extern const UnkFactory_8051DDC8 g_bulletCannonFactory0 = {
    fn_80052BC0, fn_80052BAC, fn_80052B64, fn_800525DC, UnkStartupFloat_800E2570(200.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory1 = {
    fn_80052BBC, fn_80052BAC, fn_80052B1C, fn_800525A4, UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory2 = {
    fn_80052BB8, fn_80052BAC, fn_80052AD4, fn_8005256C, UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory3 = {
    fn_80052BB4, fn_80052BAC, fn_80052A8C, fn_80052534, UnkStartupFloat_800E2570(200.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory4 = {
    fn_80052BB0, fn_80052BAC, fn_80052A44, fn_800524FC, UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory5 = {
    fn_80052BBC, fn_80052BAC, fn_800529FC, fn_800524C4, UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory6 = {
    fn_80052BBC, fn_80052BAC, fn_800529B4, fn_800525A4, UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory7 = {
    fn_80052BBC, fn_80052BAC, fn_8005296C, fn_800525A4, UnkStartupFloat_800E2570(300.0f).value};

extern "C" {

void fn_80052BC0() {}
void fn_80052BBC() {}
void fn_80052BB8() {}
void fn_80052BB4() {}
void fn_80052BB0() {}
void fn_80052BAC() {}

void fn_80052B64(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 0, s_speedSlow);
}

void fn_80052B1C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 1, s_speedFast);
}

void fn_80052AD4(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 2, s_speedFast);
}

void fn_80052A8C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 3, s_speedSlow);
}

void fn_80052A44(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 4, s_speedFast);
}

void fn_800529FC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 5, s_speedFast);
}

void fn_800529B4(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 7, s_speedFast);
}

void fn_8005296C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Cannon(*params, 8, s_speedFast);
}
}

namespace Weapon {
namespace Bullet {

UnkResult_80051B58 Cannon::TestTrajectory(const UnkParams_80051D10 &params, float maxDistance,
                                          float speed, float maxTime) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }
    int ownerId = params.m_owner.lock()->field_0x54;
    UnkBulletMotion_80052390 motion(InitMotion(params, speed));
    UnkBulletMotion_80052390 next;
    float step = s_trajectoryStep;
    int colliGroup;
    if (params.field_0x34 == 0) {
        colliGroup = 3;
    } else {
        colliGroup = 6;
    }
    {
        UnkResult_80051B58 hit(fn_8005B490(params, colliGroup));
        if (hit.field_0x34 != 0) {
            return hit;
        }
    }
    float dist = 0.0f;
    while (maxTime > 0.0f) {
        /* The original constructs an unused UnkSegment_80020A20 on the stack each iteration. */
        UnkSegment_80020A20 seg;
        next = AdvanceMotion(motion, step);
        {
            UnkResult_80051B58 hit(
                fn_8005B2F0(colliGroup, &motion.position, &next.position, ownerId));
            if (hit.field_0x34 != 0) {
                return hit;
            }
        }
        dist += fn_8040D1B4(&motion.position, &next.position);
        if (dist > maxDistance) {
            break;
        }
        motion = next;
        maxTime -= step;
    }
    return UnkResult_80051B58(false);
}

} // namespace Bullet
} // namespace Weapon

extern "C" {

UnkResult_80051B58 fn_800525DC(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedSlow, time);
}

UnkResult_80051B58 fn_800525A4(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_8005256C(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_80052534(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedSlow, time);
}

UnkResult_80051B58 fn_800524FC(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_800524C4(const UnkParams_80051D10 *params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(*params, s_maxDistance, s_speedFast, time);
}
}
