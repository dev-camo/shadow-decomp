/* Weapon::Bullet::Homing (class name from RTTI; USA (GUPE8P) 0x80056B3C..0x80058A04). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BulletHoming.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ColorARGB.h"
#include "Game/EffectElement.h"
#include "Game/LockonTarget.h"
#include "Game/MetersToUnits.h"
#include "Game/Singleton.h"
#include "Game/Target.h"
#include "Game/BulletModel.h"
#include "Game/GameState.h"
#include "Game/ResourceKey.h"
#include "Game/AudioManager.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/CharaColliManager.h"
#include "Game/SafeAcos.h"
#include "Game/WeaponEffect.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_8040_vector_types.h"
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
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Per-kind homing projectile parameters (struct and field names inferred from USA (GUPE8P)
 * 0x804AC3F0..0x804AC4D0). */
struct HomingParams {
    /* 0x00 */ int modelResKey;
    /* 0x04 */ int modelResIdx;
    /* 0x08 */ EffectLauncherIndex effectLauncher;
    /* 0x0C */ int effectId;
    /* 0x10 */ float attackPower;
    /* 0x14 */ int hitSoundId;
    /* 0x18 */ u8 field_0x18;
};
CHECK_SIZEOF(HomingParams, 0x1C);

static const HomingParams s_homingParams[8] = {
    {RESOURCE_WEAPON, 0x2E, EFFECT_LAUNCHER_COMMON, 0x1F0, 8.0f, 0x201F, 1},
    {RESOURCE_WEAPON, 0x2F, EFFECT_LAUNCHER_COMMON, 0x1F0, 8.0f, 0x201F, 1},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, 0x1C8, 8.0f, 0x2022, 0},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, 0x1CC, 16.0f, 0x2023, 0},
    {RESOURCE_WEAPON, -1, EFFECT_LAUNCHER_COMMON, 0x1C8, 4.0f, 0x2022, 0},
    {RESOURCE_EGG_SHADOW_ANDROID, 0x4, EFFECT_LAUNCHER_COMMON, 0x10D, 4.0f, 0x201F, 1},
    {RESOURCE_GUN_BIGFOOT, 0x6, EFFECT_LAUNCHER_COMMON, 0x1F0, 4.0f, 0x2022, 1},
    {-1, -1, EFFECT_LAUNCHER_BOSS, 0, 4.0f, 0x201F, 1},
};

/* Steering and speed constants (names inferred; s_group0* belongs to bullets of Side::Player
 * outside the two-player stages). */
static float s_defaultSpeed = MetersToUnits(15.0f);
static float s_defaultTurnRate = 40.0f;
static float s_defaultTurnAccel = 0.0f;
static float s_group0Speed = MetersToUnits(15.0f);
static float s_group0TurnRate = 90.0f;
static float s_group0TurnAccel = 90.0f;
static float s_kind4Speed = MetersToUnits(50.0f);
static float s_kind4TurnRate = 540.0f;
static float s_kind4TurnAccel = 90.0f;

/* Segment probe filter excluding flag bits 0x000C0018 (name inferred). */
static bool HomingProbeFilter(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x000C0018) == 0;
}

static Weapon::Bullet::BulletHit
fn_800582AC(int group, const boost::shared_ptr<Weapon::LockonTarget> &lockonTarget,
            const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<CharaColliAttack> &attack) {
    if (lockonTarget.get() != 0) {
        boost::shared_ptr<Target> target(lockonTarget->GetTarget().lock());
        if (target.get() != 0) {
            boost::shared_ptr<CharInfo> targetOwner(target->m_info.lock());
            if (targetOwner.get() != 0) {
                CharaColliManager *manager = CharaColliManagerSingleton::Instance();
                UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
                Line seg(*start, *end);
                CollisionResultList *hits =
                    probeWorld->fn_80021FE4(&seg, 3, group, HomingProbeFilter, 0);
                if (hits != 0) {
                    Weapon::Bullet::BulletHit result(false);
                    for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); it++) {
                        CollisionResult *node = *it;
                        UnkProbeHit_8001E9BC *hit = node->GetHit();
                        result.m_position = hit->GetPoint();
                        result.m_normal = hit->GetNormal();
                        result.m_movement = *end - *start;
                        result.m_rangeAttr = node->GetRangeAttr();
                        result.m_rangeKind = node->GetRangeKind();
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
    return fn_8005AFE4(group, start, end, attack);
}

static Vector3 SteerDirection(const Vector3 &curDir, const Vector3 &targetDir, float maxAngle);

namespace Weapon {
namespace Bullet {

Homing::Homing(const BulletParam &params, int kind, float range)
    : BulletBase(params), m_range(range), m_kind(kind) {
    m_target = params.m_target;
    if (m_target.get() != 0) {
        m_target->AnnounceAttack(m_owner);
    }
    m_flags.Clear();
    float speed;
    if (m_kind == 4) {
        speed = s_kind4Speed;
        m_turnRate = s_kind4TurnRate * (g_pi / 180.0f);
        m_turnAccel = s_kind4TurnAccel * (g_pi / 180.0f);
        m_flags.Set(2);
    } else if (m_side == Side::Player && !g_gameState.currentStage.isTwoPlayer) {
        speed = s_group0Speed;
        m_turnRate = s_group0TurnRate * (g_pi / 180.0f);
        m_turnAccel = s_group0TurnAccel * (g_pi / 180.0f);
        m_flags.Set(2);
    } else {
        speed = s_defaultSpeed;
        m_turnRate = s_defaultTurnRate * (g_pi / 180.0f);
        m_turnAccel = s_defaultTurnAccel * (g_pi / 180.0f);
        m_flags.Set(1);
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
        m_model = new UnkBulletModel_8005930C(s_homingParams[m_kind].modelResKey,
                                              s_homingParams[m_kind].modelResIdx);
    } else {
        m_model = 0;
    }

    m_attack = fn_8005A300(params.m_side, params.m_owner,
                           AttackCallback(boost::bind(&Homing::OnHitBefore, this, _1)),
                           AttackCallback(boost::bind(&Homing::OnHitAfter, this, _1)),
                           s_homingParams[m_kind].attackPower);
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
            Vector3 targetPos(target->fn_801E73EC(&motion.position));
            next.velocity =
                SteerDirection(motion.velocity, targetPos - motion.position, m_turnRate * dt);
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
    m_turnRate += m_turnAccel * dt;
    Weapon::Bullet::BulletPosition next(AdvanceMotion(m_motion, dt));
    m_distance += Distance(next.position, m_motion.position);

    BulletHit hit(false);
    if (m_flags.Test(2)) {
        hit = fn_800582AC(m_cullingGroup, m_target, &m_motion.position, &next.position, m_attack);
    } else {
        hit = fn_8005AFE4(m_cullingGroup, &m_motion.position, &next.position, m_attack);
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
        m_flags.Set(1);
    }

    if (m_flags.Test(1) && m_distance >= m_range) {
        OnHit(
            BulletHit(false, m_motion.position, m_motion.velocity.Normalized(), m_motion.velocity));
        delete this;
    }
}

void Homing::OnHit(const BulletHit &hit) {
    PlayEffect(hit.m_position, hit.m_normal, 0xED, m_owner);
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

} // namespace Bullet
} // namespace Weapon

extern "C" {
void fn_80056EE8();
void fn_80056EC0();
void fn_80056E98();
void fn_80056E94();
void fn_80056E4C(const Weapon::Bullet::BulletParam *params);
void fn_80056E04(const Weapon::Bullet::BulletParam *params);
void fn_80056DBC(const Weapon::Bullet::BulletParam *params);
void fn_80056D6C(const Weapon::Bullet::BulletParam *params);
void fn_80056D1C(const Weapon::Bullet::BulletParam *params);
void fn_80056CCC(const Weapon::Bullet::BulletParam *params);
void fn_80056C7C(const Weapon::Bullet::BulletParam *params);
void fn_80056C2C(const Weapon::Bullet::BulletParam *params);
void fn_80056BDC(const Weapon::Bullet::BulletParam *params);
void fn_80056B8C(const Weapon::Bullet::BulletParam *params);
void fn_80056B3C(const Weapon::Bullet::BulletParam *params);
}

/* Bullet table entries for Weapon::Bullet::Homing variants (placeholder names). */
extern const UnkFactory_8051DDC8 lbl_8051DD14 = {fn_80056EE8, fn_80056E94, fn_80056E4C, 0,
                                                 MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD28 = {fn_80056EC0, fn_80056E94, fn_80056E04, 0,
                                                 MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD3C = {fn_80056E98, fn_80056E94, fn_80056DBC, 0,
                                                 MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD50 = {0, 0, fn_80056D6C, 0, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD64 = {0, 0, fn_80056D1C, 0, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD78 = {0, 0, fn_80056CCC, 0, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DD8C = {0, 0, fn_80056C7C, 0, MetersToUnits(200.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DDA0 = {0, 0, fn_80056C2C, 0, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DDB4 = {0, 0, fn_80056BDC, 0, MetersToUnits(30.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DDC8 = {0, 0, fn_80056B8C, 0, MetersToUnits(150.0f)};
extern const UnkFactory_8051DDC8 lbl_8051DDDC = {0, 0, fn_80056B3C, 0, MetersToUnits(150.0f)};

extern "C" {

void fn_80056EE8() {
    RequestResourceByIndex(0x2E, REQUEST_FILE);
}

void fn_80056EC0() {
    RequestResourceByIndex(0x2F, REQUEST_FILE);
}

void fn_80056E98() {
    RequestResourceByIndex(0x2F, REQUEST_FILE);
}

void fn_80056E94() {}

/* Each factory creates a self-owning Homing bullet registered with BulletManagerTask by
 * BulletBase's constructor. */
void fn_80056E4C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 0, 300.0f);
}

void fn_80056E04(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 1, 300.0f);
}

void fn_80056DBC(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 1, 300.0f);
}

void fn_80056D6C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 2, lbl_8051DD50.field_0x10);
}

void fn_80056D1C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 2, lbl_8051DD64.field_0x10);
}

void fn_80056CCC(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 3, lbl_8051DD78.field_0x10);
}

void fn_80056C7C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 4, lbl_8051DD8C.field_0x10);
}

void fn_80056C2C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 5, lbl_8051DDA0.field_0x10);
}

void fn_80056BDC(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 6, lbl_8051DDB4.field_0x10);
}

void fn_80056B8C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 1, lbl_8051DDC8.field_0x10);
}

void fn_80056B3C(const Weapon::Bullet::BulletParam *params) {
    new Weapon::Bullet::Homing(*params, 7, lbl_8051DDDC.field_0x10);
}
}
