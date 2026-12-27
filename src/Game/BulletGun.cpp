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
#include "Game/MetersToUnits.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/WeaponEffect.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Projectile speeds (names inferred). */
static const float s_speed = MetersToUnits(50.0f);
static const float s_testSpeed = MetersToUnits(30.0f);

namespace Weapon {
namespace Bullet {

BulletGun::BulletGun(const BulletParam &params, float attackPower, float range, float speed,
                     int effectId, int hitKind)
    : BulletBase(params), m_range(range), m_speed(speed), m_hitKind(hitKind) {
    m_motion = fn_8005A228(params, m_speed);
    m_attack =
        fn_8005A300(params.m_side, params.m_owner,
                    AttackCallback(boost::bind(&BulletGun::OnHitBefore, this, _1)),
                    AttackCallback(boost::bind(&BulletGun::OnHitAfter, this, _1)), attackPower);
    if (m_hitKind >= 4 || m_hitKind < 2) {
        BulletHit hit(fn_8005B1F8(params, m_cullingGroup, m_attack));
        if (hit.m_isHit) {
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
    m_distance += Distance(next.position, m_motion.position);
    m_hitResult = 2;

    BulletHit hit(fn_8005AFE4(m_cullingGroup, &m_motion.position, &next.position, m_attack));
    if (hit.m_isHit) {
        OnHit(hit);
        next.position = hit.m_position;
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

void BulletGun::OnHit(const BulletHit &hit) {
    switch (m_hitKind) {
    case 0:
        PlayEffect(hit.m_position, hit.m_normal, 0xD7, m_owner);
        PlayEffect(hit.m_position, hit.m_normal, 0xD8, m_owner);
        PlayBulletHitEffect(1, hit);
        break;
    case 1:
        PlayEffect(hit.m_position, hit.m_normal, 0xDD, m_owner);
        PlayBulletHitEffect(2, hit);
        break;
    case 2:
        PlayEffect(hit.m_position, hit.m_normal, 0xD7, m_owner);
        PlayEffect(hit.m_position, hit.m_normal, 0xD8, m_owner);
        PlayBulletHitEffect(1, hit);
        break;
    case 3:
        CannonBomb::Create(this, 6, m_attack);
        break;
    case 4:
        PlayEffect(hit.m_position, hit.m_normal, 0x286, m_owner);
        break;
    case 5:
        PlayEffect(hit.m_position, hit.m_normal, 0x2FE, m_owner);
        break;
    case 6:
        PlayEffect(hit.m_position, hit.m_normal, 0x305, m_owner);
        break;
    case 7:
        PlayEffect(hit.m_position, hit.m_normal, 0x279, m_owner);
        PlayBulletHitEffect(1, hit);
        break;
    }
}

void BulletGun::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = m_speed;
}

void BulletGun::OnHitAfter(AttackCallbackParam &param) {
    m_attack->AddHit(param.m_defender);
    BulletHit *result = static_cast<BulletHit *>(param.m_payload);
    result->m_attackResult = param.m_result;
    /* An object that ignores the attack does not stop the bullet. */
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
    case ATTACK_RESULT_BLOCKED:
        m_hitResult = 1;
        result->m_isHit = true;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

void BulletGun::StartEffect(int effectId) {
    if (effectId >= 0) {
        m_effect = PlayEffect(m_motion.position, m_motion.velocity, effectId, m_owner);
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
        effect->SetBasePosition(m_motion.position);
        Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        effect->SetBaseRotation(rot);
    }
}

} // namespace Bullet
} // namespace Weapon

extern "C" {
void fn_80055B2C(const Weapon::Bullet::BulletParam *params);
void fn_80055AD0(const Weapon::Bullet::BulletParam *params);
void fn_80055A74(const Weapon::Bullet::BulletParam *params);
void fn_80055A18(const Weapon::Bullet::BulletParam *params);
void fn_800559BC(const Weapon::Bullet::BulletParam *params);
void fn_80055960(const Weapon::Bullet::BulletParam *params);
void fn_80055904(const Weapon::Bullet::BulletParam *params);
void fn_800558A8(const Weapon::Bullet::BulletParam *params);
void fn_8005584C(const Weapon::Bullet::BulletParam *params);
void fn_800557F0(const Weapon::Bullet::BulletParam *params);
void fn_80055794(const Weapon::Bullet::BulletParam *params);
void fn_80055738(const Weapon::Bullet::BulletParam *params);
void fn_800556DC(const Weapon::Bullet::BulletParam *params);
Weapon::Bullet::BulletHit fn_800554C4(const Weapon::Bullet::BulletParam &params, float time);
Weapon::Bullet::BulletHit fn_80055484(const Weapon::Bullet::BulletParam &params, float time);
}

/* Bullet table entries for Weapon::Bullet::BulletGun variants (names inferred; three of the address
 * placeholders collide with unrelated GUPJ8P .data labels). */
extern const UnkFactory_8051DDC8 g_bulletGunFactory0 = {0, 0, fn_80055B2C, 0, MetersToUnits(25.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory1 = {0, 0, fn_80055AD0, 0, MetersToUnits(25.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory2 = {0, 0, fn_80055A74, 0, MetersToUnits(40.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory3 = {0, 0, fn_80055A18, 0, MetersToUnits(60.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory4 = {0, 0, fn_80055A18, 0, MetersToUnits(60.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory5 = {0, 0, fn_800559BC, 0, MetersToUnits(25.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory6 = {0, 0, fn_80055960, 0, MetersToUnits(25.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory7 = {0, 0, fn_80055904, 0, MetersToUnits(25.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory8 = {0, 0, fn_800558A8, 0, MetersToUnits(40.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory9 = {0, 0, fn_8005584C, fn_800554C4,
                                                        MetersToUnits(200.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory10 = {0, 0, fn_800557F0, fn_80055484,
                                                         MetersToUnits(200.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory11 = {0, 0, fn_80055794, 0,
                                                         MetersToUnits(10.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory12 = {0, 0, fn_80055738, 0,
                                                         MetersToUnits(20.0f)};
extern const UnkFactory_8051DDC8 g_bulletGunFactory13 = {0, 0, fn_800556DC, 0,
                                                         MetersToUnits(60.0f)};

extern "C" {

/* Each factory creates a self-owning BulletGun registered with BulletManagerTask by BulletBase's
 * constructor. */
void fn_80055B2C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory0.field_0x10, s_speed, 0xE2, 0);
}

void fn_80055AD0(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory1.field_0x10, s_speed, 0x1C3, 0);
}

void fn_80055A74(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 4.0f, g_bulletGunFactory2.field_0x10, s_speed, 0xE6, 0);
}

void fn_80055A18(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 6.0f, g_bulletGunFactory3.field_0x10, s_speed, 0xE6, 0);
}

void fn_800559BC(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory5.field_0x10, s_speed, 0x185, 0);
}

void fn_80055960(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory6.field_0x10, s_speed, 0xEA, 1);
}

void fn_80055904(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 2.0f, g_bulletGunFactory7.field_0x10, s_speed, 0xEA, 1);
}

void fn_800558A8(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 5.0f, g_bulletGunFactory8.field_0x10, s_speed, 0x282, 1);
}

void fn_8005584C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 6.0f, g_bulletGunFactory9.field_0x10, s_speed, 0xE6, 2);
}

void fn_800557F0(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 8.0f, g_bulletGunFactory10.field_0x10, s_speed, 0x130,
                                  3);
}

void fn_80055794(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 4.0f, g_bulletGunFactory11.field_0x10, s_speed, 0x1FA,
                                  5);
}

void fn_80055738(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 8.0f, g_bulletGunFactory12.field_0x10, s_speed, 0x2FA,
                                  6);
}

void fn_800556DC(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::BulletGun(*params, 32.0f, g_bulletGunFactory13.field_0x10, s_speed, 0x277,
                                  7);
}
}

namespace Weapon {
namespace Bullet {

BulletHit BulletGun::TestTrajectory(const BulletParam &params, float range, float speed,
                                    float time) {
    if (params.m_owner.expired()) {
        return BulletHit(false);
    }

    /* params.m_owner was checked with expired() above. */
    int userID = params.m_owner.lock()->GetUserID();
    Weapon::Bullet::BulletPosition cur(fn_8005A228(params, speed));
    Weapon::Bullet::BulletPosition next;
    int group;
    if (params.m_side == Side::Player) {
        group = CULLING_GROUP_PLAYER_ATTACK;
    } else {
        group = CULLING_GROUP_ENEMY_ATTACK;
    }
    float dist = 0.0f;

    while (time > 0.0f) {
        /* The original constructs an unused Line on the stack each iteration. */
        Line seg;
        next = AdvanceMotion(cur, 0.25f);
        {
            BulletHit hit(fn_8005B2F0(group, &cur.position, &next.position, userID));
            if (hit.m_isHit) {
                return hit;
            }
        }
        dist += Distance(cur.position, next.position);
        if (dist > range) {
            break;
        }
        cur = next;
        time -= 0.25f;
    }

    return BulletHit(false);
}

} // namespace Bullet
} // namespace Weapon

extern "C" {

Weapon::Bullet::BulletHit fn_800554C4(const Weapon::Bullet::BulletParam &params, float time) {
    return Weapon::Bullet::BulletGun::TestTrajectory(params, g_bulletGunFactory9.field_0x10,
                                                     s_speed, time);
}

Weapon::Bullet::BulletHit fn_80055484(const Weapon::Bullet::BulletParam &params, float time) {
    return Weapon::Bullet::BulletGun::TestTrajectory(params, g_bulletGunFactory10.field_0x10,
                                                     s_testSpeed, time);
}
}
