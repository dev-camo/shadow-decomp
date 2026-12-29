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
#include "Game/BulletUtility.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/HealingUnit.h"
#include "Game/MetersToUnits.h"
#include "Game/AttackWeakList.h"
#include "Game/AudioLoopManager.h"
#include "Game/EffectManagerPJS.h"
#include "Game/AudioManager.h"
#include "Game/WeaponEffect.h"
#include "Game/Geometry.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Effect::System::EffectElement;
using HealingUnit::HealingBlast;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The constants of the flight. The variable editor of the E3 2005 prototype (G9SJ8P, 0x80070408)
 * calls all but the first "Speed Hi", "Speed Low", "Gravity" and "Estimate Delta". */
static const float s_maxDistance = MetersToUnits(100.0f);
static float s_speedHi = MetersToUnits(45.0f);
static float s_speedLow = MetersToUnits(30.0f);
static float s_gravity = MetersToUnits(-3.3f);
static float s_estimateDelta = 0.125f;

/* The parameters of a kind (names inferred). */
struct CannonParams {
    /* 0x00 */ float damage;
    /* 0x04 */ float range;
    /* 0x08 */ int effectId;
};
CHECK_SIZEOF(CannonParams, 0xC);

static CannonParams s_cannonParams[Weapon::Bullet::CannonKind::Count] = {
    {4.0f, MetersToUnits(20.0f), 0x111},   {8.0f, MetersToUnits(30.0f), 0x10D},
    {16.0f, MetersToUnits(30.0f), 0x11F},  {4.0f, MetersToUnits(20.0f), 0x130},
    {8.0f, MetersToUnits(20.0f), 0x130},   {8.0f, MetersToUnits(30.0f), 0x188},
    {99.0f, MetersToUnits(999.0f), 0x188}, {0.0f, MetersToUnits(30.0f), 0x1FD},
    {0.0f, MetersToUnits(30.0f), 0x1FD},
};

namespace Weapon {
namespace Bullet {

Cannon::Cannon(const BulletParam &params, CannonKind::Id kind, float speed)
    : BulletBase(params), m_kind(kind) {
    m_motion = InitMotion(params, speed);
    m_range = s_cannonParams[m_kind].range;
    m_attack = CreateAttack(
        params.m_side, params.m_owner, AttackCallback(boost::bind(&Cannon::OnHitBefore, this, _1)),
        AttackCallback(boost::bind(&Cannon::OnHitAfter, this, _1)), s_cannonParams[m_kind].damage);
    BulletHit hit(TestMuzzleHit(params, m_cullingGroup, m_attack));
    if (hit.m_isHit) {
        m_motion.position = hit.m_position;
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
    BulletHit hit(TestHit(m_cullingGroup, &m_motion.position, &next.position, m_attack));
    if (hit.m_isHit) {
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

Weapon::Bullet::BulletPosition Cannon::InitMotion(const BulletParam &params, float speed) {
    Vector3 vel;
    vel = params.m_direction.Normalized() * speed;
    return Weapon::Bullet::BulletPosition(params.m_position, vel,
                                          Angle3(ForwardToAngles(-params.m_direction), 0.0f));
}

} // namespace Bullet
} // namespace Weapon

Weapon::Bullet::BulletPosition::BulletPosition(const Vector3 &pos, const Vector3 &vel,
                                               const Angle3 &rot)
    : position(pos), velocity(vel), rotation(rot) {}

namespace Weapon {
namespace Bullet {

Weapon::Bullet::BulletPosition Cannon::AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                     float dt) {
    Vector3 gravity(0.0f, s_gravity, 0.0f);
    Vector3 nextPos(motion.position + motion.velocity * dt + gravity * 0.5f * dt * dt);
    Vector3 nextVel(motion.velocity + gravity * dt);
    return Weapon::Bullet::BulletPosition(nextPos, nextVel,
                                          Angle3(ForwardToAngles(-nextVel), 0.0f));
}

void Cannon::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = m_motion.velocity.Length();
    if (0.0f == param.m_damage) {
        BulletHit *result = static_cast<BulletHit *>(param.m_payload);
        result->m_isHit = true;
        param.m_isCancelled = true;
    }
}

void Cannon::OnHitAfter(AttackCallbackParam &param) {
    m_attack->AddHit(param.m_defender);
    BulletHit *result = static_cast<BulletHit *>(param.m_payload);
    result->m_attackResult = param.m_result;
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
    case ATTACK_RESULT_BLOCKED:
        result->m_isHit = true;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

void Cannon::OnHit(const BulletHit &hit) {
    boost::shared_ptr<CharaColliAttack> prevAttack;
    switch (hit.m_attackResult) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_DESTROYED:
        prevAttack = m_attack;
        break;
    default:
        break;
    }
    switch (m_kind) {
    case CannonKind::HealCannon01:
        AudioManager::Instance()->Play(SE_SY46_HEALCANNON2, &hit.m_position, 0, SE_OPTION_POSITION);
        HealingBlast::Create(m_owner, &hit.m_position, HealingBlast::TYPE_LEVEL1);
        break;
    case CannonKind::HealCannon02:
        AudioManager::Instance()->Play(SE_SY46_HEALCANNON2, &hit.m_position, 0, SE_OPTION_POSITION);
        HealingBlast::Create(m_owner, &hit.m_position, HealingBlast::TYPE_LEVEL2);
        break;
    default:
        CannonBomb::Create(this, m_kind, prevAttack);
        break;
    }
}

void Cannon::StartEffect() {
    int effectId = s_cannonParams[m_kind].effectId;
    if (effectId >= 0) {
        m_effect = PlayEffect(m_motion.position, m_motion.velocity, effectId, m_owner);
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

/* In the E3 2005 prototype (G9SJ8P, such as 0x80070408) each of the five adds an editor for the
 * constants of this file. The release has no such editors. */
static void InitializeGrenadeBullet() {}
static void InitializeBazookaBullet() {}
static void InitializeTankCannonBullet() {}
static void InitializeBlackBarrelBullet() {}
static void InitializeBigBarrelBullet() {}
static void FinalizeCannonBullet() {}

static void CreateGrenadeBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::Grenade, s_speedLow);
}

static void CreateBazookaBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::Bazooka, s_speedHi);
}

static void CreateTankCannonBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::TankCannon, s_speedHi);
}

static void CreateBlackBarrelBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::BlackBarrel, s_speedLow);
}

static void CreateBigBarrelBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::BigBarrel, s_speedHi);
}

static void CreateEggBazookaBullet(const BulletParam &params) {
    new Cannon(params, CannonKind::EggBazooka, s_speedHi);
}

static void CreateHealCannon01Bullet(const BulletParam &params) {
    new Cannon(params, CannonKind::HealCannon01, s_speedHi);
}

static void CreateHealCannon02Bullet(const BulletParam &params) {
    new Cannon(params, CannonKind::HealCannon02, s_speedHi);
}

BulletHit Cannon::EstimateHit(const BulletParam &params, float maxDistance, float speed,
                              float maxTime) {
    if (params.m_owner.expired()) {
        return BulletHit(false);
    }
    int userID = params.m_owner.lock()->GetUserID();
    Weapon::Bullet::BulletPosition motion(InitMotion(params, speed));
    Weapon::Bullet::BulletPosition next;
    float step = s_estimateDelta;
    int group;
    if (params.m_side == Side::Player) {
        group = CULLING_GROUP_PLAYER_ATTACK;
    } else {
        group = CULLING_GROUP_ENEMY_ATTACK;
    }
    {
        BulletHit hit(TestMuzzleHit(params, group));
        if (hit.m_isHit) {
            return hit;
        }
    }
    float dist = 0.0f;
    while (maxTime > 0.0f) {
        /* The original constructs an unused Line on the stack each iteration. */
        Line seg;
        next = AdvanceMotion(motion, step);
        {
            BulletHit hit(TestHit(group, &motion.position, &next.position, userID));
            if (hit.m_isHit) {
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
    return BulletHit(false);
}

static BulletHit EstimateGrenadeHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedLow, time);
}

static BulletHit EstimateBazookaHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedHi, time);
}

static BulletHit EstimateTankCannonHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedHi, time);
}

static BulletHit EstimateBlackBarrelHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedLow, time);
}

static BulletHit EstimateBigBarrelHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedHi, time);
}

static BulletHit EstimateEggBazookaHit(const BulletParam &params, float time) {
    return Cannon::EstimateHit(params, s_maxDistance, s_speedHi, time);
}

} // namespace Bullet
} // namespace Weapon

const Weapon::Bullet::Description g_grenadeBulletDescription = {
    Weapon::Bullet::InitializeGrenadeBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateGrenadeBullet,
    Weapon::Bullet::EstimateGrenadeHit,
    MetersToUnits(20.0f),
};
const Weapon::Bullet::Description g_bazookaBulletDescription = {
    Weapon::Bullet::InitializeBazookaBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateBazookaBullet,
    Weapon::Bullet::EstimateBazookaHit,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_tankCannonBulletDescription = {
    Weapon::Bullet::InitializeTankCannonBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateTankCannonBullet,
    Weapon::Bullet::EstimateTankCannonHit,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_blackBarrelBulletDescription = {
    Weapon::Bullet::InitializeBlackBarrelBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateBlackBarrelBullet,
    Weapon::Bullet::EstimateBlackBarrelHit,
    MetersToUnits(20.0f),
};
const Weapon::Bullet::Description g_bigBarrelBulletDescription = {
    Weapon::Bullet::InitializeBigBarrelBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateBigBarrelBullet,
    Weapon::Bullet::EstimateBigBarrelHit,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_eggBazookaBulletDescription = {
    Weapon::Bullet::InitializeBazookaBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateEggBazookaBullet,
    Weapon::Bullet::EstimateEggBazookaHit,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_healCannon01BulletDescription = {
    Weapon::Bullet::InitializeBazookaBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateHealCannon01Bullet,
    Weapon::Bullet::EstimateBazookaHit,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_healCannon02BulletDescription = {
    Weapon::Bullet::InitializeBazookaBullet,
    Weapon::Bullet::FinalizeCannonBullet,
    Weapon::Bullet::CreateHealCannon02Bullet,
    Weapon::Bullet::EstimateBazookaHit,
    MetersToUnits(30.0f),
};
