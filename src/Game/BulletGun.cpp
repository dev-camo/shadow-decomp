/* Weapon::Bullet::BulletGun (class name from RTTI; USA (GUPE8P) 0x80055484..0x80056B3C). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BulletGun.h"
#include "Game/BulletCannonBomb.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/EffectElement.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Projectile speeds (names inferred).
 * Matching workaround: the original sets these floats with a start-up function in .ctors (a
 * constant initialiser would place them in .sdata without .ctors). UnkStartupFloat_800E2570 stands
 * in for the original initialiser expression. */
static const float s_speed = UnkStartupFloat_800E2570(500.0f).value;
static const float s_testSpeed = UnkStartupFloat_800E2570(300.0f).value;

namespace Weapon {
namespace Bullet {

BulletGun::BulletGun(const UnkParams_80051D10 &params, float attackPower, float range, float speed,
                     int effectId, int hitKind)
    : BulletBase(params), m_range(range), m_speed(speed), m_hitKind(hitKind) {
    m_motion = fn_8005A228(params, m_speed);
    m_attack = fn_8005A300(params.field_0x34, params.m_owner,
                           AttackCallback(boost::bind(&BulletGun::OnAttackCallback0, this, _1)),
                           AttackCallback(boost::bind(&BulletGun::OnAttackCallback1, this, _1)),
                           attackPower);
    if (m_hitKind >= 4 || m_hitKind < 2) {
        UnkResult_80051B58 hit(fn_8005B1F8(params, field_0x34, m_attack));
        if (hit.field_0x34 != 0) {
            OnHit(hit);
            delete this;
            return;
        }
    }
    StartEffect(effectId);
    m_state = 0;
}

BulletGun::~BulletGun() {
    Cleanup();
}

Weapon::Bullet::BulletPosition
BulletGun::AdvanceMotion(const Weapon::Bullet::BulletPosition &motion, float dt) {
    return Weapon::Bullet::BulletPosition(motion.position + motion.velocity * dt, motion.velocity,
                                          motion.rotation);
}

void BulletGun::Update(float dt) {
    switch (m_state) {
    case 0:
        UpdateFly(dt);
        break;
    case 1:
        Cleanup();
        m_state++;
        break;
    case 2:
        delete this;
        break;
    }
}

void BulletGun::UpdateFly(float dt) {
    Weapon::Bullet::BulletPosition next(AdvanceMotion(m_motion, dt));
    m_distance += fn_8040D1B4(&next.position, &m_motion.position);
    m_hitResult = 2;

    UnkResult_80051B58 hit(fn_8005AFE4(field_0x34, &m_motion.position, &next.position, m_attack));
    if (hit.field_0x34 != 0) {
        OnHit(hit);
        next.position = hit.field_0x0;
        m_state++;
    }

    m_motion = next;
    UpdateEffect();

    if (m_distance >= m_range) {
        delete this;
    }
}

void BulletGun::Cleanup() {
    if (m_attack.get() != 0) {
        m_attack.reset();
    }
    StopEffect();
}

void BulletGun::OnHit(const UnkResult_80051B58 &hit) {
    switch (m_hitKind) {
    case 0:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xD7, m_owner);
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xD8, m_owner);
        fn_802B3FE8(1, hit);
        break;
    case 1:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xDD, m_owner);
        fn_802B3FE8(2, hit);
        break;
    case 2:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xD7, m_owner);
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xD8, m_owner);
        fn_802B3FE8(1, hit);
        break;
    case 3:
        CannonBomb::Create(this, 6, m_attack);
        break;
    case 4:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0x286, m_owner);
        break;
    case 5:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0x2FE, m_owner);
        break;
    case 6:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0x305, m_owner);
        break;
    case 7:
        fn_8005E32C(hit.field_0x0, hit.field_0xC, 0x279, m_owner);
        fn_802B3FE8(1, hit);
        break;
    }
}

void BulletGun::OnAttackCallback0(AttackCallbackParam &param) {
    param.field_0x34 = fn_8040CEE8(m_motion.velocity);
    param.field_0x4C = m_speed;
}

void BulletGun::OnAttackCallback1(AttackCallbackParam &param) {
    m_attack->fn_800532F8(param.field_0x8);
    UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.field_0x58);
    result->field_0x38 = param.field_0x54;
    /* The original emits a 9-entry jump table covering cases 0..8, with 0, 2, 4, 6, 7 and 8
     * empty. */
    switch (param.field_0x54) {
    case 1:
    case 3:
    case 5:
        m_hitResult = 1;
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

void BulletGun::StartEffect(int effectId) {
    if (effectId >= 0) {
        m_effect = fn_8005E32C(m_motion.position, m_motion.velocity, effectId, m_owner);
    }
    UpdateEffect();
}

void BulletGun::StopEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        m_effect.reset();
    }
}

void BulletGun::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        fn_80425E4C(effect.get(), m_motion.position);
        Fn8040Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        fn_80425D94(effect.get(), rot);
    }
}

} // namespace Bullet
} // namespace Weapon

extern "C" {
void fn_80055B2C(const UnkParams_80051D10 *params);
void fn_80055AD0(const UnkParams_80051D10 *params);
void fn_80055A74(const UnkParams_80051D10 *params);
void fn_80055A18(const UnkParams_80051D10 *params);
void fn_800559BC(const UnkParams_80051D10 *params);
void fn_80055960(const UnkParams_80051D10 *params);
void fn_80055904(const UnkParams_80051D10 *params);
void fn_800558A8(const UnkParams_80051D10 *params);
void fn_8005584C(const UnkParams_80051D10 *params);
void fn_800557F0(const UnkParams_80051D10 *params);
void fn_80055794(const UnkParams_80051D10 *params);
void fn_80055738(const UnkParams_80051D10 *params);
void fn_800556DC(const UnkParams_80051D10 *params);
UnkResult_80051B58 fn_800554C4(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_80055484(const UnkParams_80051D10 &params, float time);
}

/* Bullet table entries for Weapon::Bullet::BulletGun variants (names inferred; three of the
 * address placeholders collide with unrelated GUPJ8P .data labels).
 * Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores for field_0x10. */
extern const UnkFactory_8051DDC8 g_bulletGunFactory0 = {0, 0, fn_80055B2C, 0,
                                                        UnkStartupFloat_800E2570(250.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory1 = {0, 0, fn_80055AD0, 0,
                                                        UnkStartupFloat_800E2570(250.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory2 = {0, 0, fn_80055A74, 0,
                                                        UnkStartupFloat_800E2570(400.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory3 = {0, 0, fn_80055A18, 0,
                                                        UnkStartupFloat_800E2570(600.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory4 = {0, 0, fn_80055A18, 0,
                                                        UnkStartupFloat_800E2570(600.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory5 = {0, 0, fn_800559BC, 0,
                                                        UnkStartupFloat_800E2570(250.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory6 = {0, 0, fn_80055960, 0,
                                                        UnkStartupFloat_800E2570(250.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory7 = {0, 0, fn_80055904, 0,
                                                        UnkStartupFloat_800E2570(250.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory8 = {0, 0, fn_800558A8, 0,
                                                        UnkStartupFloat_800E2570(400.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory9 = {0, 0, fn_8005584C, fn_800554C4,
                                                        UnkStartupFloat_800E2570(2000.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory10 = {0, 0, fn_800557F0, fn_80055484,
                                                         UnkStartupFloat_800E2570(2000.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory11 = {0, 0, fn_80055794, 0,
                                                         UnkStartupFloat_800E2570(100.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory12 = {0, 0, fn_80055738, 0,
                                                         UnkStartupFloat_800E2570(200.0f).value};
extern const UnkFactory_8051DDC8 g_bulletGunFactory13 = {0, 0, fn_800556DC, 0,
                                                         UnkStartupFloat_800E2570(600.0f).value};

extern "C" {

/* Each factory creates a self-owning BulletGun registered with BulletManagerTask by BulletBase's
 * constructor. */
void fn_80055B2C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory0.field_0x10, s_speed, 0xE2, 0);
}

void fn_80055AD0(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory1.field_0x10, s_speed, 0x1C3, 0);
}

void fn_80055A74(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 4.0f, g_bulletGunFactory2.field_0x10, s_speed, 0xE6, 0);
}

void fn_80055A18(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 6.0f, g_bulletGunFactory3.field_0x10, s_speed, 0xE6, 0);
}

void fn_800559BC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory5.field_0x10, s_speed, 0x185, 0);
}

void fn_80055960(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory6.field_0x10, s_speed, 0xEA, 1);
}

void fn_80055904(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory7.field_0x10, s_speed, 0xEA, 1);
}

void fn_800558A8(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 5.0f, g_bulletGunFactory8.field_0x10, s_speed, 0x282, 1);
}

void fn_8005584C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 6.0f, g_bulletGunFactory9.field_0x10, s_speed, 0xE6, 2);
}

void fn_800557F0(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 8.0f, g_bulletGunFactory10.field_0x10, s_speed, 0x130,
                                  3);
}

void fn_80055794(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 4.0f, g_bulletGunFactory11.field_0x10, s_speed, 0x1FA,
                                  5);
}

void fn_80055738(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 8.0f, g_bulletGunFactory12.field_0x10, s_speed, 0x2FA,
                                  6);
}

void fn_800556DC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::BulletGun(*params, 32.0f, g_bulletGunFactory13.field_0x10, s_speed, 0x277,
                                  7);
}
}

namespace Weapon {
namespace Bullet {

UnkResult_80051B58 BulletGun::TestTrajectory(const UnkParams_80051D10 &params, float range,
                                             float speed, float time) {
    if (params.m_owner.expired()) {
        return UnkResult_80051B58(false);
    }

    /* params.m_owner was checked with expired() above. */
    int ownerId = params.m_owner.lock()->field_0x54;
    Weapon::Bullet::BulletPosition cur(fn_8005A228(params, speed));
    Weapon::Bullet::BulletPosition next;
    int colliGroup;
    if (params.field_0x34 == 0) {
        colliGroup = 3;
    } else {
        colliGroup = 6;
    }
    float dist = 0.0f;

    while (time > 0.0f) {
        /* The original constructs an unused Line on the stack each iteration. */
        Line seg;
        next = AdvanceMotion(cur, 0.25f);
        {
            UnkResult_80051B58 hit(fn_8005B2F0(colliGroup, &cur.position, &next.position, ownerId));
            if (hit.field_0x34 != 0) {
                return hit;
            }
        }
        dist += fn_8040D1B4(&cur.position, &next.position);
        if (dist > range) {
            break;
        }
        cur = next;
        time -= 0.25f;
    }

    return UnkResult_80051B58(false);
}

} // namespace Bullet
} // namespace Weapon

extern "C" {

UnkResult_80051B58 fn_800554C4(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::BulletGun::TestTrajectory(params, g_bulletGunFactory9.field_0x10,
                                                     s_speed, time);
}

UnkResult_80051B58 fn_80055484(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::BulletGun::TestTrajectory(params, g_bulletGunFactory10.field_0x10,
                                                     s_testSpeed, time);
}
}
