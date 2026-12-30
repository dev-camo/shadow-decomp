/* Weapon::Bullet::Homing (class name from RTTI; USA (GUPE8P) 0x80056B3C..0x80058A04). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BulletHoming.h"
#include "Game/BossEffectId.h"
#include "Game/BulletUtility.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/ColorARGB.h"
#include "Game/CommonEffectId.h"
#include "Game/EffectElement.h"
#include "Game/EnemyFile.h"
#include "Game/LockonTarget.h"
#include "Game/MetersToUnits.h"
#include "Game/Singleton.h"
#include "Game/Target.h"
#include "Game/BulletModel.h"
#include "Game/GameState.h"
#include "Game/ResourceKey.h"
#include "Game/AudioManager.h"
#include "Game/CollisionManager.h"
#include "Game/CharaColliManager.h"
#include "Game/SafeAcos.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/SoundId.h"
#include "Game/WeaponFile.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The parameters of a kind (names inferred). */
struct HomingParams {
    /* 0x00 */ int modelResKey;
    /* 0x04 */ int modelResIdx;
    /* 0x08 */ EffectLauncherIndex effectLauncher;
    /* 0x0C */ int effectId;
    /* 0x10 */ float damage;
    /* 0x14 */ int hitSoundId;
    /* 0 for the worms and the AirBolt, 1 for the others; nothing reads it. */
    /* 0x18 */ u8 field_0x18;
};
CHECK_SIZEOF(HomingParams, 0x1C);

static const HomingParams s_homingParams[Weapon::Bullet::HomingKind::Count] = {
    {RESOURCE_WEAPON, WeaponFile::BL_GUN_LOC00_DFF, EFFECT_LAUNCHER_COMMON,
     COMMON_EFFECT_GUN_ROCKET_FIRE, 8.0f, SE_WV31_EXPLOSION05, 1},
    {RESOURCE_WEAPON, WeaponFile::BL_GUN_LOC01_DFF, EFFECT_LAUNCHER_COMMON,
     COMMON_EFFECT_GUN_ROCKET_FIRE, 8.0f, SE_WV31_EXPLOSION05, 1},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, COMMON_EFFECT_BK_BL_WSHOOTER_S, 8.0f,
     SE_WV34_EXPLOSION05, 0},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, COMMON_EFFECT_BK_BL_WSHOOTER_L, 16.0f,
     SE_WV35_EXPLOSION06, 0},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, COMMON_EFFECT_BK_BL_WSHOOTER_S, 4.0f,
     SE_WV34_EXPLOSION05, 0},
    {RESOURCE_EGG_SHADOW_ANDROID, EggShadowAndroidFile::SHADOWROBOROCKET_DFF,
     EFFECT_LAUNCHER_COMMON, COMMON_EFFECT_GUN_BAZOOKA_SMOKE, 4.0f, SE_WV31_EXPLOSION05, 1},
    {RESOURCE_GUN_BIGFOOT, GunBigfootFile::EFFBFMISSILE_DFF, EFFECT_LAUNCHER_COMMON,
     COMMON_EFFECT_GUN_ROCKET_FIRE, 4.0f, SE_WV34_EXPLOSION05, 1},
    {-1, -1, EFFECT_LAUNCHER_BOSS, EGG_LAST_MECH_EFFECT_EGGMISSILE, 4.0f, SE_WV31_EXPLOSION05, 1},
};

/* The speed of a bullet, how fast it turns towards its target (in degrees per second) and how fast
 * that grows: for most bullets, for those of a player outside the two-player stages (Side::Player),
 * and for the AirBolt's. The variable editor of the E3 2005 prototype (G9SJ8P, 0x8007508C) calls
 * the first three "Speed", "Rotate Speed" and "Rotate Speed Inc". */
static float s_speed = MetersToUnits(15.0f);
static float s_rotateSpeed = 40.0f;
static float s_rotateSpeedInc = 0.0f;
static float s_playerSpeed = MetersToUnits(15.0f);
static float s_playerRotateSpeed = 90.0f;
static float s_playerRotateSpeedInc = 90.0f;
static float s_airBoltSpeed = MetersToUnits(50.0f);
static float s_airBoltRotateSpeed = 540.0f;
static float s_airBoltRotateSpeedInc = 90.0f;

/* The filter of TestTargetHit: rejects what has one of the flags 0x000C0018 (name inferred). */
static bool IsHomingBulletTarget(const CollisionFilterRecord *record) {
    return (record->flags & 0x000C0018) == 0;
}

/* TestHit for a bullet that hits its target alone (name inferred): it goes through everything that
 * does not belong to the target's owner, and of what does only an object with a damage callback can
 * stop it. Without a target, or when its owner is gone, it is TestHit. */
static Weapon::Bullet::BulletHit
TestTargetHit(int cullingGroup, const boost::shared_ptr<Weapon::LockonTarget> &lockonTarget,
              const Vector3 *start, const Vector3 *end,
              const boost::shared_ptr<CharaColliAttack> &attack) {
    if (lockonTarget.get() != 0) {
        boost::shared_ptr<Target> target(lockonTarget->GetTarget().lock());
        if (target.get() != 0) {
            boost::shared_ptr<CharInfo> targetOwner(target->m_info.lock());
            if (targetOwner.get() != 0) {
                CharaColliManager *manager = CharaColliManagerSingleton::Instance();
                CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
                Line seg(*start, *end);
                CollisionResultList *hits = collisionManager->FindHits(
                    &seg, COLLISION_QUERY_ALL, cullingGroup, IsHomingBulletTarget, 0);
                if (hits != 0) {
                    Weapon::Bullet::BulletHit result(false);
                    for (CollisionResultIterator it(hits->Begin()); it != hits->End(); it++) {
                        CollisionResult *node = *it;
                        CollisionDetail *detail = node->GetDetail();
                        result.m_position = detail->GetPoint();
                        result.m_normal = detail->GetNormal();
                        result.m_movement = *end - *start;
                        result.m_rangeAttr = node->GetRangeAttr();
                        result.m_surfaceKind = node->GetSurfaceKind();
                        boost::shared_ptr<CharaColliBase> colliBase(node->GetTarget().lock());
                        boost::shared_ptr<CharInfo> hitOwner;
                        if (colliBase.get() != 0) {
                            boost::shared_ptr<CharaColliBaseCharInfo> colliInfo(
                                boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase));
                            if (colliInfo.get() != 0) {
                                hitOwner = colliInfo->GetOwner().lock();
                            }
                        }
                        if (hitOwner == targetOwner && attack.get() != 0 &&
                            manager->HasDamageCallback(node)) {
                            manager->RunAttackCallbacks(attack, node, &result);
                            result.m_isSurface = false;
                        }
                        if (result.m_isHit) {
                            break;
                        }
                    }
                    delete hits;
                    return result;
                }
                return Weapon::Bullet::BulletHit(false);
            }
        }
    }
    return Weapon::Bullet::TestHit(cullingGroup, start, end, attack);
}

static Vector3 SteerDirection(const Vector3 &curDir, const Vector3 &targetDir, float maxAngle);

namespace Weapon {
namespace Bullet {

Homing::Homing(const BulletParam &params, HomingKind::Id kind, float range)
    : BulletBase(params), m_range(range), m_kind(kind) {
    m_target = params.m_target;
    if (m_target.get() != 0) {
        m_target->AnnounceAttack(m_owner);
    }
    m_flags.Clear();
    float speed;
    if (m_kind == HomingKind::AirBolt) {
        speed = s_airBoltSpeed;
        m_rotateSpeed = s_airBoltRotateSpeed * (g_pi / 180.0f);
        m_rotateSpeedInc = s_airBoltRotateSpeedInc * (g_pi / 180.0f);
        m_flags.Set(FLAG_TARGET_ONLY);
    } else if (m_side == Side::Player && !g_gameState.currentStage.isTwoPlayer) {
        speed = s_playerSpeed;
        m_rotateSpeed = s_playerRotateSpeed * (g_pi / 180.0f);
        m_rotateSpeedInc = s_playerRotateSpeedInc * (g_pi / 180.0f);
        m_flags.Set(FLAG_TARGET_ONLY);
    } else {
        speed = s_speed;
        m_rotateSpeed = s_rotateSpeed * (g_pi / 180.0f);
        m_rotateSpeedInc = s_rotateSpeedInc * (g_pi / 180.0f);
        m_flags.Set(FLAG_LIMITED_RANGE);
    }

    m_motion.position = params.m_position;
    m_motion.rotation = AnglesToRotation(ForwardToAngles(-params.m_direction));

    float fwdSpeed = Dot(params.m_shooterVelocity, params.m_direction.Normalized());
    float extraSpeed = 0.0f;
    if (fwdSpeed > extraSpeed) {
        extraSpeed = fwdSpeed;
    }
    m_motion.velocity = params.m_direction.Normalized() * (speed + extraSpeed);

    if (s_homingParams[m_kind].modelResIdx >= 0) {
        m_model =
            new BulletModel(s_homingParams[m_kind].modelResKey, s_homingParams[m_kind].modelResIdx);
    } else {
        m_model = 0;
    }

    m_attack = CreateAttack(
        params.m_side, params.m_owner, AttackCallback(boost::bind(&Homing::OnHitBefore, this, _1)),
        AttackCallback(boost::bind(&Homing::OnHitAfter, this, _1)), s_homingParams[m_kind].damage);
    if (m_attack.get() != 0) {
        m_attack->m_kindFlags |= ATTACK_KIND_HOMING_BULLET;
    }
    StartEffect(s_homingParams[m_kind].effectLauncher, s_homingParams[m_kind].effectId);
}

Homing::~Homing() {
    if (m_model != 0) {
        delete m_model;
    }
    if (m_attack.get() != 0) {
        m_attack.reset();
    }
    StopEffect();
}

} // namespace Bullet
} // namespace Weapon

/* Rotates curDir toward targetDir by at most maxAngle radians (name inferred). */
static Vector3 SteerDirection(const Vector3 &curDir, const Vector3 &targetDir, float maxAngle) {
    Vector3 axis(Cross(curDir, targetDir).Normalized());
    float angle = SafeAcos(Dot(curDir.Normalized(), targetDir.Normalized()));
    if (angle < maxAngle) {
        return targetDir.Normalized();
    }
    Matrix34 rot = AxisAngleToMatrix(axis, maxAngle);
    return (rot * curDir).Normalized();
}

namespace Weapon {
namespace Bullet {

Weapon::Bullet::BulletPosition Homing::AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                     float dt) {
    Weapon::Bullet::BulletPosition next;
    if (m_target.get() != 0 && m_target->IsValid()) {
        boost::shared_ptr<Target> target(m_target->GetTarget().lock());
        if (target.get() != 0) {
            Vector3 targetPos(target->GetClosestPoint(&motion.position));
            next.velocity =
                SteerDirection(motion.velocity, targetPos - motion.position, m_rotateSpeed * dt);
            next.velocity.Normalize();
            next.velocity *= motion.velocity.Length();
        } else {
            next.velocity = motion.velocity;
        }
    } else {
        next.velocity = motion.velocity;
    }

    next.position = motion.position + motion.velocity * dt;
    next.rotation = AnglesToRotation(ForwardToAngles(-motion.velocity));
    return next;
}

void Homing::Update(float dt) {
    m_rotateSpeed += m_rotateSpeedInc * dt;
    Weapon::Bullet::BulletPosition next(AdvanceMotion(m_motion, dt));
    m_distance += Distance(next.position, m_motion.position);

    BulletHit hit(false);
    if (m_flags.Test(FLAG_TARGET_ONLY)) {
        hit = TestTargetHit(m_cullingGroup, m_target, &m_motion.position, &next.position, m_attack);
    } else {
        hit = TestHit(m_cullingGroup, &m_motion.position, &next.position, m_attack);
    }

    if (hit.m_isHit) {
        OnHit(hit);
        m_motion = next;
        m_motion.position = hit.m_position;
        delete this;
        return;
    }

    m_motion = next;
    if (m_model != 0) {
        m_model->UpdateTransform(m_motion);
    }
    UpdateEffect();

    if (m_target.get() != 0 && m_target->IsValid()) {
        m_target->UpdateMarkReference(m_motion.position);
    } else {
        m_flags.Set(FLAG_LIMITED_RANGE);
    }

    if (m_flags.Test(FLAG_LIMITED_RANGE) && m_distance >= m_range) {
        OnHit(
            BulletHit(false, m_motion.position, m_motion.velocity.Normalized(), m_motion.velocity));
        delete this;
    }
}

void Homing::OnHit(const BulletHit &hit) {
    PlayEffect(hit.m_position, hit.m_normal, COMMON_EFFECT_HIT_MISSILE, m_owner);
    int soundId = s_homingParams[m_kind].hitSoundId;
    if (soundId >= 0) {
        AudioManager::Instance()->Play(static_cast<u16>(soundId), &hit.m_position, 0,
                                       SE_OPTION_POSITION);
    }
}

void Homing::StartEffect(EffectLauncherIndex launcher, int effectId) {
    m_effect = PlayEffect(launcher, &m_motion.position, &m_motion.velocity, effectId, m_owner);
    /* The original constructs an unused ColorARGB(0xC8, 0xC8, 0xC8). */
    ColorARGB unusedColor(0xC8, 0xC8, 0xC8);
}

void Homing::StopEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        m_effect.reset();
    }
}

void Homing::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0) {
        effect->SetBasePosition(m_motion.position);
        Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        effect->SetBaseRotation(rot);
    }
}

void Homing::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = m_motion.velocity.Length();
}

void Homing::OnHitAfter(AttackCallbackParam &param) {
    m_attack->AddHit(param.m_defender);
    BulletHit *result = static_cast<BulletHit *>(param.m_payload);
    result->m_attackResult = param.m_result;
    /* An object that ignores the attack does not stop the bullet. */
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

/* Each requests the model of its missile. */
static void InitializeAntiTankMissileBullet() {
    RequestResourceByIndex(WeaponFile::BL_GUN_LOC00_DFF, REQUEST_FILE);
}

static void InitializeRocketLauncher4Bullet() {
    RequestResourceByIndex(WeaponFile::BL_GUN_LOC01_DFF, REQUEST_FILE);
}

static void InitializeRocketLauncher8Bullet() {
    RequestResourceByIndex(WeaponFile::BL_GUN_LOC01_DFF, REQUEST_FILE);
}

static void FinalizeMissileBullet() {}

static void CreateAntiTankMissileBullet(const BulletParam &params) {
    new Homing(params, HomingKind::AntiTankMissile, MetersToUnits(30.0f));
}

static void CreateRocketLauncher4Bullet(const BulletParam &params) {
    new Homing(params, HomingKind::RocketLauncher, MetersToUnits(30.0f));
}

static void CreateRocketLauncher8Bullet(const BulletParam &params) {
    new Homing(params, HomingKind::RocketLauncher, MetersToUnits(30.0f));
}

static void CreateWormShooterBullet(const BulletParam &params) {
    new Homing(params, HomingKind::WormShooter, g_wormShooterBulletDescription.range);
}

static void CreateWideWormShooterBullet(const BulletParam &params) {
    new Homing(params, HomingKind::WormShooter, g_wideWormShooterBulletDescription.range);
}

static void CreateBigWormShooterBullet(const BulletParam &params) {
    new Homing(params, HomingKind::BigWormShooter, g_bigWormShooterBulletDescription.range);
}

static void CreateAirBoltBullet(const BulletParam &params) {
    new Homing(params, HomingKind::AirBolt, g_airBoltBulletDescription.range);
}

static void CreateEggShadowAndroidBullet(const BulletParam &params) {
    new Homing(params, HomingKind::EggShadowAndroid, g_eggShadowAndroidBulletDescription.range);
}

static void CreateGunBigfootBullet(const BulletParam &params) {
    new Homing(params, HomingKind::GunBigfoot, g_gunBigfootBulletDescription.range);
}

static void CreateArkCannonBullet(const BulletParam &params) {
    new Homing(params, HomingKind::RocketLauncher, g_arkCannonBulletDescription.range);
}

static void CreateEggLastMechBullet(const BulletParam &params) {
    new Homing(params, HomingKind::EggLastMech, g_eggLastMechBulletDescription.range);
}

} // namespace Bullet
} // namespace Weapon

const Weapon::Bullet::Description g_antiTankMissileBulletDescription = {
    Weapon::Bullet::InitializeAntiTankMissileBullet,
    Weapon::Bullet::FinalizeMissileBullet,
    Weapon::Bullet::CreateAntiTankMissileBullet,
    0,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_rocketLauncher4BulletDescription = {
    Weapon::Bullet::InitializeRocketLauncher4Bullet,
    Weapon::Bullet::FinalizeMissileBullet,
    Weapon::Bullet::CreateRocketLauncher4Bullet,
    0,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_rocketLauncher8BulletDescription = {
    Weapon::Bullet::InitializeRocketLauncher8Bullet,
    Weapon::Bullet::FinalizeMissileBullet,
    Weapon::Bullet::CreateRocketLauncher8Bullet,
    0,
    MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_wormShooterBulletDescription = {
    0, 0, Weapon::Bullet::CreateWormShooterBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_wideWormShooterBulletDescription = {
    0, 0, Weapon::Bullet::CreateWideWormShooterBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_bigWormShooterBulletDescription = {
    0, 0, Weapon::Bullet::CreateBigWormShooterBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_airBoltBulletDescription = {
    0, 0, Weapon::Bullet::CreateAirBoltBullet, 0, MetersToUnits(200.0f),
};
const Weapon::Bullet::Description g_eggShadowAndroidBulletDescription = {
    0, 0, Weapon::Bullet::CreateEggShadowAndroidBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_gunBigfootBulletDescription = {
    0, 0, Weapon::Bullet::CreateGunBigfootBullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_arkCannonBulletDescription = {
    0, 0, Weapon::Bullet::CreateArkCannonBullet, 0, MetersToUnits(150.0f),
};
const Weapon::Bullet::Description g_eggLastMechBulletDescription = {
    0, 0, Weapon::Bullet::CreateEggLastMechBullet, 0, MetersToUnits(150.0f),
};
