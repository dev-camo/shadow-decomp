/* Weapon::Bullet::BulletGun (class name from RTTI; USA (GUPE8P) 0x80055484..0x80056B3C). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Weapon/Bullet/BulletGun.h"
#include "Game/Weapon/Bullet/BulletCannonBomb.h"
#include "Game/Weapon/Bullet/BulletMark.h"
#include "Game/Weapon/Bullet/BulletUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The speed of the bullets, and the one with which EstimateBKBatteryHit follows a bullet of the
 * BKBattery, although that flies with s_speed too (names inferred). */
static const float s_speed = MetersToUnits(50.0f);
static const float s_estimateSpeed = MetersToUnits(30.0f);

namespace Weapon {
namespace Bullet {

BulletGun::BulletGun(const BulletParam &params, int effectId, float damage, float range,
                     float speed, HitKind::Id hitKind)
    : BulletBase(params), m_range(range), m_speed(speed), m_hitKind(hitKind) {
    m_motion = InitMotion(params, m_speed);
    m_attack = CreateAttack(params.m_side, params.m_owner,
                            AttackCallback(boost::bind(&BulletGun::OnHitBefore, this, _1)),
                            AttackCallback(boost::bind(&BulletGun::OnHitAfter, this, _1)), damage);
    switch (m_hitKind) {
    case HitKind::GunBattery:
    case HitKind::BKBattery:
        break;
    default: {
        BulletHit hit(TestMuzzleHit(params, m_cullingGroup, m_attack));
        if (hit.m_isHit) {
            OnHit(hit);
            delete this;
            return;
        }
        break;
    }
    }
    StartEffect(effectId);
    m_state = STATE_FLY;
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
    case STATE_FLY:
        UpdateFly(dt);
        break;
    case STATE_HIT:
        Cleanup();
        m_state++;
        break;
    case STATE_END:
        delete this;
        break;
    }
}

void BulletGun::UpdateFly(float dt) {
    Weapon::Bullet::BulletPosition next(AdvanceMotion(m_motion, dt));
    m_distance += Distance(next.position, m_motion.position);
    m_hitResult = HIT_RESULT_NONE;

    BulletHit hit(TestHit(m_cullingGroup, &m_motion.position, &next.position, m_attack));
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
    if (m_attack) {
        m_attack.reset();
    }
    StopEffect();
}

void BulletGun::OnHit(const BulletHit &hit) {
    switch (m_hitKind) {
    case HitKind::Gun:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_GUN_HIT_A, m_owner);
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_GUN_HIT_B, m_owner);
        PlayMark(MarkKind::Gun, hit);
        break;
    case HitKind::LightShot:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_BK_HIT_A, m_owner);
        PlayMark(MarkKind::Bk, hit);
        break;
    case HitKind::GunBattery:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_GUN_HIT_A, m_owner);
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_GUN_HIT_B, m_owner);
        PlayMark(MarkKind::Gun, hit);
        break;
    case HitKind::BKBattery:
        CannonBomb::Create(this, CannonKind::BKBattery, m_attack);
        break;
    case HitKind::HeavyShot:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_BK_HIT_B, m_owner);
        break;
    case HitKind::Katana01:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_SPCL_HIT_KATANA, m_owner);
        break;
    case HitKind::Katana02:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_SPCL_HIT_KATANA_LV2, m_owner);
        break;
    case HitKind::ShadowRifle:
        PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_SPCL_HIT_SHADOW, m_owner);
        PlayMark(MarkKind::Gun, hit);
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
        m_hitResult = HIT_RESULT_STOPPED;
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
    if (effect) {
        effect->Deactivate();
        m_effect.reset();
    }
}

void BulletGun::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->SetBasePosition(m_motion.position);
        Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        effect->SetBaseRotation(rot);
    }
}

static void CreateHandGunBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_GUN_BULLET_GUN00, 2.0f, g_handGunBulletDescription.range,
                  s_speed, HitKind::Gun);
}

static void CreateSubMachineGunBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_GUN_BULLET_GUN01, 2.0f,
                  g_subMachineGunBulletDescription.range, s_speed, HitKind::Gun);
}

static void CreateAutoRifleBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_GUN_BULLET_GUN02, 4.0f, g_autoRifleBulletDescription.range,
                  s_speed, HitKind::Gun);
}

static void CreateAntiAircraftRifleBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_GUN_BULLET_GUN02, 6.0f,
                  g_antiAircraftRifleBulletDescription.range, s_speed, HitKind::Gun);
}

static void CreateEggGunBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_EGG_BULLET_GUN, 2.0f, g_eggGunBulletDescription.range,
                  s_speed, HitKind::Gun);
}

static void CreateLightShotBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_BK_BULLET_A, 2.0f, g_lightShotBulletDescription.range,
                  s_speed, HitKind::LightShot);
}

static void CreateFlashShotBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_BK_BULLET_A, 2.0f, g_flashShotBulletDescription.range,
                  s_speed, HitKind::LightShot);
}

static void CreateHeavyShotBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_BK_BULLET_B, 5.0f, g_heavyShotBulletDescription.range,
                  s_speed, HitKind::LightShot);
}

static void CreateGunBatteryBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_GUN_BULLET_GUN02, 6.0f, g_gunBatteryBulletDescription.range,
                  s_speed, HitKind::GunBattery);
}

static void CreateBKBatteryBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_BK_BL_CANNON, 8.0f, g_bkBatteryBulletDescription.range,
                  s_speed, HitKind::BKBattery);
}

static void CreateKatana01Bullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_SPCL_BL_KATANA, 4.0f, g_katana01BulletDescription.range,
                  s_speed, HitKind::Katana01);
}

static void CreateKatana02Bullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_SPCL_BL_KATANA_LV2, 8.0f, g_katana02BulletDescription.range,
                  s_speed, HitKind::Katana02);
}

static void CreateShadowRifleBullet(const BulletParam &params) {
    new BulletGun(params, COMMON_EFFECT_SPCL_BL_SHADOW, 32.0f, g_shadowRifleBulletDescription.range,
                  s_speed, HitKind::ShadowRifle);
}

BulletHit BulletGun::EstimateHit(const BulletParam &params, float range, float speed, float time) {
    if (params.m_owner.expired()) {
        return BulletHit(false);
    }

    /* params.m_owner was checked with expired() above. */
    int userID = params.m_owner.lock()->GetUserID();
    Weapon::Bullet::BulletPosition cur(InitMotion(params, speed));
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
            BulletHit hit(TestHit(group, &cur.position, &next.position, userID));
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

static BulletHit EstimateGunBatteryHit(const BulletParam &params, float time) {
    return BulletGun::EstimateHit(params, g_gunBatteryBulletDescription.range, s_speed, time);
}

static BulletHit EstimateBKBatteryHit(const BulletParam &params, float time) {
    return BulletGun::EstimateHit(params, g_bkBatteryBulletDescription.range, s_estimateSpeed,
                                  time);
}

} // namespace Bullet
} // namespace Weapon

const Weapon::Bullet::Description g_handGunBulletDescription = {
    0, 0, Weapon::Bullet::CreateHandGunBullet, 0, MetersToUnits(25.0f),
};
const Weapon::Bullet::Description g_subMachineGunBulletDescription = {
    0, 0, Weapon::Bullet::CreateSubMachineGunBullet, 0, MetersToUnits(25.0f),
};
const Weapon::Bullet::Description g_autoRifleBulletDescription = {
    0, 0, Weapon::Bullet::CreateAutoRifleBullet, 0, MetersToUnits(40.0f),
};
const Weapon::Bullet::Description g_antiAircraftRifleBulletDescription = {
    0, 0, Weapon::Bullet::CreateAntiAircraftRifleBullet, 0, MetersToUnits(60.0f),
};
/* The vulcan shoots the bullets of the anti-aircraft rifle. */
const Weapon::Bullet::Description g_vulcanBulletDescription = {
    0, 0, Weapon::Bullet::CreateAntiAircraftRifleBullet, 0, MetersToUnits(60.0f),
};
const Weapon::Bullet::Description g_eggGunBulletDescription = {
    0, 0, Weapon::Bullet::CreateEggGunBullet, 0, MetersToUnits(25.0f),
};
const Weapon::Bullet::Description g_lightShotBulletDescription = {
    0, 0, Weapon::Bullet::CreateLightShotBullet, 0, MetersToUnits(25.0f),
};
const Weapon::Bullet::Description g_flashShotBulletDescription = {
    0, 0, Weapon::Bullet::CreateFlashShotBullet, 0, MetersToUnits(25.0f),
};
const Weapon::Bullet::Description g_heavyShotBulletDescription = {
    0, 0, Weapon::Bullet::CreateHeavyShotBullet, 0, MetersToUnits(40.0f),
};
const Weapon::Bullet::Description g_gunBatteryBulletDescription = {
    0,
    0,
    Weapon::Bullet::CreateGunBatteryBullet,
    Weapon::Bullet::EstimateGunBatteryHit,
    MetersToUnits(200.0f),
};
const Weapon::Bullet::Description g_bkBatteryBulletDescription = {
    0,
    0,
    Weapon::Bullet::CreateBKBatteryBullet,
    Weapon::Bullet::EstimateBKBatteryHit,
    MetersToUnits(200.0f),
};
const Weapon::Bullet::Description g_katana01BulletDescription = {
    0, 0, Weapon::Bullet::CreateKatana01Bullet, 0, MetersToUnits(10.0f),
};
const Weapon::Bullet::Description g_katana02BulletDescription = {
    0, 0, Weapon::Bullet::CreateKatana02Bullet, 0, MetersToUnits(20.0f),
};
const Weapon::Bullet::Description g_shadowRifleBulletDescription = {
    0, 0, Weapon::Bullet::CreateShadowRifleBullet, 0, MetersToUnits(60.0f),
};
