/* Weapon::Bullet::Cannon (class name from RTTI; USA (GUPE8P) 0x800524C4..0x800544A8). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
/* Matching workaround: include order and data-only headers are load-bearing for this object.
 * CharaColliBaseCharInfo.h and TNumEdit.h emit the RTTI records for CharaColliBase,
 * CharaColliBaseCharInfo, TNumEdit, TNumEditFloat, TNumEditInt and TNumEditHex;
 * AudioLoopManager.h and EffectManagerPJS.h emit the two Singleton::s_instance records in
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
#include "Game/MetersToUnits.h"
#include "Game/AttackWeakList.h"
#include "Game/AudioLoopManager.h"
#include "Game/EffectManagerPJS.h"
#include "Game/AudioManager.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Ballistic tuning constants (names inferred). */
static const float s_maxDistance = MetersToUnits(100.0f);
static float s_speedFast = MetersToUnits(45.0f);
static float s_speedSlow = MetersToUnits(30.0f);
static const float s_gravity = MetersToUnits(-3.3f);
static float s_trajectoryStep = 0.125f;

/* Per-kind cannon parameters (struct and field names inferred from USA (GUPE8P)
 * 0x8051D880..0x8051D8EC). */
struct CannonParams {
    /* 0x00 */ float attackPower;
    /* 0x04 */ float range;
    /* 0x08 */ int effectId;
};
CHECK_SIZEOF(CannonParams, 0xC);

static CannonParams s_cannonParams[9] = {
    {4.0f, MetersToUnits(20.0f), 0x111},   {8.0f, MetersToUnits(30.0f), 0x10D},
    {16.0f, MetersToUnits(30.0f), 0x11F},  {4.0f, MetersToUnits(20.0f), 0x130},
    {8.0f, MetersToUnits(20.0f), 0x130},   {8.0f, MetersToUnits(30.0f), 0x188},
    {99.0f, MetersToUnits(999.0f), 0x188}, {0.0f, MetersToUnits(30.0f), 0x1FD},
    {0.0f, MetersToUnits(30.0f), 0x1FD},
};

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
    UnkResult_80051B58 hit(fn_8005B1F8(params, m_cullingGroup, m_attack));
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
    Weapon::Bullet::BulletPosition next(AdvanceMotion(m_motion, dt));
    m_distance += Distance(next.position, m_motion.position);
    UnkResult_80051B58 hit(
        fn_8005AFE4(m_cullingGroup, &m_motion.position, &next.position, m_attack));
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

Weapon::Bullet::BulletPosition Cannon::InitMotion(const UnkParams_80051D10 &params, float speed) {
    Vector3 vel;
    vel = params.field_0x1C.Normalized() * speed;
    return Weapon::Bullet::BulletPosition(params.field_0x10, vel,
                                          UnkRotation3(ForwardToAngles(-params.field_0x1C), 0.0f));
}

} // namespace Bullet
} // namespace Weapon

Weapon::Bullet::BulletPosition::BulletPosition(const Vector3 &pos, const Vector3 &vel,
                                               const UnkRotation3 &rot)
    : position(pos), velocity(vel), rotation(rot) {}

namespace Weapon {
namespace Bullet {

Weapon::Bullet::BulletPosition Cannon::AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                     float dt) {
    Vector3 gravity(0.0f, s_gravity, 0.0f);
    Vector3 nextPos(motion.position + motion.velocity * dt + gravity * 0.5f * dt * dt);
    Vector3 nextVel(motion.velocity + gravity * dt);
    return Weapon::Bullet::BulletPosition(nextPos, nextVel,
                                          UnkRotation3(ForwardToAngles(-nextVel), 0.0f));
}

void Cannon::OnAttackCallback0(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = m_motion.velocity.Length();
    if (0.0f == param.m_damage) {
        UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.m_payload);
        result->field_0x34 = 1;
        param.m_isCancelled = true;
    }
}

void Cannon::OnAttackCallback1(AttackCallbackParam &param) {
    m_attack->AddHit(param.m_defender);
    UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.m_payload);
    result->field_0x38 = param.m_result;
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
    case ATTACK_RESULT_BLOCKED:
        result->field_0x34 = 1;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

void Cannon::OnHit(const UnkResult_80051B58 &hit) {
    boost::shared_ptr<CharaColliAttack> prevAttack;
    switch (hit.field_0x38) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
        prevAttack = m_attack;
        break;
    default:
        break;
    }
    switch (m_kind) {
    case 7:
        AudioManager::Instance()->Play(0xE02E, &hit.field_0x0, 0, SE_OPTION_POSITION);
        fn_80107060(m_owner, &hit.field_0x0, 0);
        break;
    case 8:
        AudioManager::Instance()->Play(0xE02E, &hit.field_0x0, 0, SE_OPTION_POSITION);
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
        effect->SetBasePosition(m_motion.position);
        Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        effect->SetBaseRotation(rot);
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
UnkResult_80051B58 fn_800525DC(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_800525A4(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_8005256C(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_80052534(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_800524FC(const UnkParams_80051D10 &params, float time);
UnkResult_80051B58 fn_800524C4(const UnkParams_80051D10 &params, float time);
}

/* Bullet table entries for Weapon::Bullet::Cannon variants (names inferred; three of the address
 * placeholders collide with unrelated GUPP8P .data labels). */
extern const UnkFactory_8051DDC8 g_bulletCannonFactory0 = {fn_80052BC0, fn_80052BAC, fn_80052B64,
                                                           fn_800525DC, MetersToUnits(20.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory1 = {fn_80052BBC, fn_80052BAC, fn_80052B1C,
                                                           fn_800525A4, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory2 = {fn_80052BB8, fn_80052BAC, fn_80052AD4,
                                                           fn_8005256C, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory3 = {fn_80052BB4, fn_80052BAC, fn_80052A8C,
                                                           fn_80052534, MetersToUnits(20.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory4 = {fn_80052BB0, fn_80052BAC, fn_80052A44,
                                                           fn_800524FC, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory5 = {fn_80052BBC, fn_80052BAC, fn_800529FC,
                                                           fn_800524C4, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory6 = {fn_80052BBC, fn_80052BAC, fn_800529B4,
                                                           fn_800525A4, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 g_bulletCannonFactory7 = {fn_80052BBC, fn_80052BAC, fn_8005296C,
                                                           fn_800525A4, MetersToUnits(30.0f)};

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
    int userID = params.m_owner.lock()->GetUserID();
    Weapon::Bullet::BulletPosition motion(InitMotion(params, speed));
    Weapon::Bullet::BulletPosition next;
    float step = s_trajectoryStep;
    int group;
    if (params.field_0x34 == 0) {
        group = CULLING_GROUP_PLAYER_ATTACK;
    } else {
        group = CULLING_GROUP_ENEMY_ATTACK;
    }
    {
        UnkResult_80051B58 hit(fn_8005B490(params, group));
        if (hit.field_0x34 != 0) {
            return hit;
        }
    }
    float dist = 0.0f;
    while (maxTime > 0.0f) {
        /* The original constructs an unused Line on the stack each iteration. */
        Line seg;
        next = AdvanceMotion(motion, step);
        {
            UnkResult_80051B58 hit(fn_8005B2F0(group, &motion.position, &next.position, userID));
            if (hit.field_0x34 != 0) {
                return hit;
            }
        }
        dist += Distance(motion.position, next.position);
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

UnkResult_80051B58 fn_800525DC(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedSlow, time);
}

UnkResult_80051B58 fn_800525A4(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_8005256C(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_80052534(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedSlow, time);
}

UnkResult_80051B58 fn_800524FC(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedFast, time);
}

UnkResult_80051B58 fn_800524C4(const UnkParams_80051D10 &params, float time) {
    return Weapon::Bullet::Cannon::TestTrajectory(params, s_maxDistance, s_speedFast, time);
}
}
