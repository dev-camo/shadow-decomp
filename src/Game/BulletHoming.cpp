/* Weapon::Bullet::Homing (class name from RTTI; USA (GUPE8P) 0x80056B3C..0x80058A04). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BulletHoming.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/EffectElement.h"
#include "Game/LockonTarget.h"
#include "Game/Singleton.h"
#include "Game/Target.h"
#include "Game/UnkBulletModel_8005930C.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <dolphin/types.h>

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultList;

/* Per-kind homing projectile parameters (struct and field names inferred from USA (GUPE8P)
 * 0x804AC3F0..0x804AC4D0). */
struct HomingParams {
    /* 0x00 */ int modelResKey;
    /* 0x04 */ int modelResIdx;
    /* 0x08 */ int effectLauncher;
    /* 0x0C */ int effectId;
    /* 0x10 */ float attackPower;
    /* 0x14 */ int hitSoundId;
    /* 0x18 */ u8 field_0x18;
};
CHECK_SIZEOF(HomingParams, 0x1C);

static const HomingParams s_homingParams[8] = {
    {0x2, 0x2E, 0, 0x1F0, 8.0f, 0x201F, 1}, {0x2, 0x2F, 0, 0x1F0, 8.0f, 0x201F, 1},
    {0x2, -1, 0, 0x1C8, 8.0f, 0x2022, 0},   {0x2, -1, 0, 0x1CC, 16.0f, 0x2023, 0},
    {0x2, -1, 0, 0x1C8, 4.0f, 0x2022, 0},   {0x15, 0x4, 0, 0x10D, 4.0f, 0x201F, 1},
    {0x9, 0x6, 0, 0x1F0, 4.0f, 0x2022, 1},  {-1, -1, 3, 0, 4.0f, 0x201F, 1},
};

/* Steering and speed constants (names inferred; s_group0* is used when field_0x28 == 0 and
 * lbl_8057D6A0.field_0xA8.field_0xA == 0).
 * Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores for the three
 * speed floats. */
static float s_defaultSpeed = UnkStartupFloat_800E2570(150.0f).value;
static float s_defaultTurnRate = 40.0f;
static float s_defaultTurnAccel = 0.0f;
static float s_group0Speed = UnkStartupFloat_800E2570(150.0f).value;
static float s_group0TurnRate = 90.0f;
static float s_group0TurnAccel = 90.0f;
static float s_kind4Speed = UnkStartupFloat_800E2570(500.0f).value;
static float s_kind4TurnRate = 540.0f;
static float s_kind4TurnAccel = 90.0f;

/* Segment probe filter excluding flag bits 0x000C0018 (name inferred). */
static bool HomingProbeFilter(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x000C0018) == 0;
}

extern "C" boost::weak_ptr<CharaColliBase>
fn_800587A0(const boost::weak_ptr<CharaColliBase> *source) {
    return *source;
}

extern "C" boost::weak_ptr<CharInfo> fn_800586EC(CharaColliBaseCharInfo *colli) {
    return colli->m_owner;
}

/* NonMatching residual (1/66 functions): pure GPR allocation permutation on r22..r31 (all 234
 * instructions, control flow, stack offsets and calls match; target allocates r28..r31 to the
 * incoming return-pointer/start/end/attack parameters and r22..r27 to the loop locals, whereas
 * MWCC here simplifies the four parameters at degree 28 < 29 in pass 2 and gives them r23..r26). */
static UnkResult_80051B58 fn_800582AC(int arg0,
                                      const boost::shared_ptr<Weapon::LockonTarget> &lockonTarget,
                                      const Fn8040Vector3 *start, const Fn8040Vector3 *end,
                                      const boost::shared_ptr<CharaColliAttack> &attack) {
    if (lockonTarget.get() != 0) {
        boost::shared_ptr<Target> target(lockonTarget->fn_80061050().lock());
        if (target.get() != 0) {
            boost::shared_ptr<CharInfo> targetOwner(target->m_info.lock());
            if (targetOwner.get() != 0) {
                UnkWorld_80021B08 *world = WorldSingleton::Instance();
                UnkWorld_80020D40 *probeWorld = ProbeWorldSingleton::Instance();
                UnkSegment_80020A20 seg(*start, *end);
                CollisionResultList *hits =
                    fn_80021FE4(probeWorld, &seg, 3, arg0, HomingProbeFilter, 0);
                if (hits != 0) {
                    UnkResult_80051B58 result(false);
                    CollisionResult *node;
                    for (UnkProbeIterator_80027374 it(hits->fn_8001EE04());
                         (node = it.node) != hits->fn_8001EDEC(); fn_80027374(&it, 0)) {
                        UnkProbeHit_8001E9BC *hit = node->hit;
                        result.field_0x0 = *fn_8001E9BC(hit);
                        result.field_0xC = *fn_800266D4(hit);
                        result.field_0x18 = *end - *start;
                        result.field_0x2C = fn_80026588(node) & 0x0FFFFFFF;
                        result.field_0x30 = fn_80026588(node) >> 28;
                        boost::shared_ptr<CharaColliBase> colliBase(
                            fn_800587A0(&node->target).lock());
                        boost::shared_ptr<CharInfo> hitOwner;
                        if (colliBase.get() != 0) {
                            boost::shared_ptr<CharaColliBaseCharInfo> colliInfo(
                                boost::dynamic_pointer_cast<CharaColliBaseCharInfo>(colliBase));
                            if (colliInfo.get() != 0) {
                                hitOwner = fn_800586EC(colliInfo.get()).lock();
                            }
                        }
                        if (hitOwner == targetOwner && attack.get() != 0 &&
                            fn_800C3ED4(world, node)) {
                            fn_800C40C4(world, boost::weak_ptr<CharaColliAttack>(attack), node,
                                        &result);
                            result.field_0x35 = 0;
                        }
                        if (result.field_0x34 != 0) {
                            break;
                        }
                    }
                    delete hits;
                    return result;
                }
                return UnkResult_80051B58(false);
            }
        }
    }
    return fn_8005AFE4(arg0, start, end, attack);
}

static Fn8040Vector3 SteerDirection(const Fn8040Vector3 &curDir, const Fn8040Vector3 &targetDir,
                                    float maxAngle);

namespace Weapon {
namespace Bullet {

Homing::Homing(const UnkParams_80051D10 &params, int kind, float range)
    : BulletBase(params), m_range(range), m_kind(kind) {
    m_target = params.m_target;
    if (m_target.get() != 0) {
        m_target->fn_80060E58(m_owner);
    }
    m_flags.Clear();
    float speed;
    if (m_kind == 4) {
        speed = s_kind4Speed;
        m_turnRate = s_kind4TurnRate * (lbl_805FAD38 / 180.0f);
        m_turnAccel = s_kind4TurnAccel * (lbl_805FAD38 / 180.0f);
        m_flags.Set(2);
    } else if (field_0x28 == 0 && lbl_8057D6A0.field_0xA8.field_0xA == 0) {
        speed = s_group0Speed;
        m_turnRate = s_group0TurnRate * (lbl_805FAD38 / 180.0f);
        m_turnAccel = s_group0TurnAccel * (lbl_805FAD38 / 180.0f);
        m_flags.Set(2);
    } else {
        speed = s_defaultSpeed;
        m_turnRate = s_defaultTurnRate * (lbl_805FAD38 / 180.0f);
        m_turnAccel = s_defaultTurnAccel * (lbl_805FAD38 / 180.0f);
        m_flags.Set(1);
    }

    m_motion.position = params.field_0x10;
    m_motion.rotation = fn_800576CC(fn_8040F760(fn_80016284(params.field_0x1C)));

    float fwdSpeed = fn_8040CF90(params.field_0x28, fn_8040CEE8(params.field_0x1C));
    float extraSpeed = 0.0f;
    if (fwdSpeed > extraSpeed) {
        extraSpeed = fwdSpeed;
    }
    m_motion.velocity = fn_8040CEE8(params.field_0x1C) * (speed + extraSpeed);

    if (s_homingParams[m_kind].modelResIdx >= 0) {
        m_model = new UnkBulletModel_8005930C(s_homingParams[m_kind].modelResKey,
                                              s_homingParams[m_kind].modelResIdx);
    } else {
        m_model = 0;
    }

    m_attack = fn_8005A300(params.field_0x34, params.m_owner,
                           AttackCallback(boost::bind(&Homing::OnAttackCallback0, this, _1)),
                           AttackCallback(boost::bind(&Homing::OnAttackCallback1, this, _1)),
                           s_homingParams[m_kind].attackPower);
    if (m_attack.get() != 0) {
        m_attack->field_0x40 |= 0x800;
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
static Fn8040Vector3 SteerDirection(const Fn8040Vector3 &curDir, const Fn8040Vector3 &targetDir,
                                    float maxAngle) {
    Fn8040Vector3 axis(fn_8040CEE8(fn_8040CFB8(curDir, targetDir)));
    float angle = fn_80015D68(fn_8040CF90(fn_8040CEE8(curDir), fn_8040CEE8(targetDir)));
    if (angle < maxAngle) {
        return fn_8040CEE8(targetDir);
    }
    Fn8040Matrix34 rot = fn_8040FD8C(axis, maxAngle);
    return fn_8040CEE8(fn_8040B67C(rot, curDir));
}

extern "C" UnkRotation3 fn_800576CC(const Fn8040Vector2 &angles) {
    UnkRotation3 out;
    out.x = angles.x;
    out.y = angles.y;
    out.z = 0.0f;
    return out;
}

namespace Weapon {
namespace Bullet {

UnkBulletMotion_80052390 Homing::AdvanceMotion(const UnkBulletMotion_80052390 &motion, float dt) {
    UnkBulletMotion_80052390 next;
    if (m_target.get() != 0 && m_target->fn_80061110()) {
        boost::shared_ptr<Target> target(m_target->fn_80061050().lock());
        if (target.get() != 0) {
            Fn8040Vector3 targetPos(target->fn_801E73EC(&motion.position));
            next.velocity =
                SteerDirection(motion.velocity, targetPos - motion.position, m_turnRate * dt);
            fn_8040CE74(&next.velocity);
            fn_8040CE38(&next.velocity, fn_8040CF50(motion.velocity));
        } else {
            next.velocity = motion.velocity;
        }
    } else {
        next.velocity = motion.velocity;
    }

    next.position = motion.position + motion.velocity * dt;
    next.rotation = fn_800576CC(fn_8040F760(fn_80016284(motion.velocity)));
    return next;
}

void Homing::Update(float dt) {
    m_turnRate += m_turnAccel * dt;
    UnkBulletMotion_80052390 next(AdvanceMotion(m_motion, dt));
    m_distance += fn_8040D1B4(&next.position, &m_motion.position);

    UnkResult_80051B58 hit(false);
    if (m_flags.Test(2)) {
        hit = fn_800582AC(field_0x34, m_target, &m_motion.position, &next.position, m_attack);
    } else {
        hit = fn_8005AFE4(field_0x34, &m_motion.position, &next.position, m_attack);
    }

    if (hit.field_0x34 != 0) {
        OnHit(hit);
        m_motion = next;
        m_motion.position = hit.field_0x0;
        delete this;
        return;
    }

    m_motion = next;
    if (m_model != 0) {
        m_model->UpdateTransform(m_motion);
    }
    UpdateEffect();

    if (m_target.get() != 0 && m_target->fn_80061110()) {
        m_target->fn_800610B4(m_motion.position);
    } else {
        m_flags.Set(1);
    }

    if (m_flags.Test(1) && m_distance >= m_range) {
        OnHit(UnkResult_80051B58(false, m_motion.position, fn_8040CEE8(m_motion.velocity),
                                 m_motion.velocity));
        delete this;
    }
}

void Homing::OnHit(const UnkResult_80051B58 &hit) {
    fn_8005E32C(hit.field_0x0, hit.field_0xC, 0xED, m_owner);
    int soundId = s_homingParams[m_kind].hitSoundId;
    if (soundId >= 0) {
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), static_cast<u16>(soundId),
                    &hit.field_0x0, 0, 1);
    }
}

void Homing::StartEffect(int launcherIdx, int effectId) {
    m_effect = fn_8005E374(launcherIdx, &m_motion.position, &m_motion.velocity, effectId, m_owner);
    /* The original constructs an unused UnkDebugColor_802E0E84(0xC8, 0xC8, 0xC8). */
    UnkDebugColor_802E0E84 unusedColor(0xC8, 0xC8, 0xC8);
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
        fn_80425E4C(effect.get(), &m_motion.position);
        Fn8040Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        fn_80425D94(effect.get(), rot);
    }
}

void Homing::OnAttackCallback0(AttackCallbackParam &param) {
    param.field_0x34 = fn_8040CEE8(m_motion.velocity);
    param.field_0x4C = fn_8040CF50(m_motion.velocity);
}

void Homing::OnAttackCallback1(AttackCallbackParam &param) {
    m_attack->fn_800532F8(param.field_0x8);
    UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.field_0x58);
    result->field_0x38 = param.field_0x54;
    /* The original emits a 9-entry jump table covering cases 0..8, with 0, 2, 4, 6, 7 and 8
     * empty. */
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

} // namespace Bullet
} // namespace Weapon

extern "C" {
void fn_80056EE8();
void fn_80056EC0();
void fn_80056E98();
void fn_80056E94();
void fn_80056E4C(const UnkParams_80051D10 *params);
void fn_80056E04(const UnkParams_80051D10 *params);
void fn_80056DBC(const UnkParams_80051D10 *params);
void fn_80056D6C(const UnkParams_80051D10 *params);
void fn_80056D1C(const UnkParams_80051D10 *params);
void fn_80056CCC(const UnkParams_80051D10 *params);
void fn_80056C7C(const UnkParams_80051D10 *params);
void fn_80056C2C(const UnkParams_80051D10 *params);
void fn_80056BDC(const UnkParams_80051D10 *params);
void fn_80056B8C(const UnkParams_80051D10 *params);
void fn_80056B3C(const UnkParams_80051D10 *params);
}

/* Bullet table entries for Weapon::Bullet::Homing variants (placeholder names).
 * Matching workaround: UnkStartupFloat_800E2570 emits the original .ctors stores for field_0x10. */
extern const UnkFactory_8051DDC8 lbl_8051DD14 = {fn_80056EE8, fn_80056E94, fn_80056E4C, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD28 = {fn_80056EC0, fn_80056E94, fn_80056E04, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD3C = {fn_80056E98, fn_80056E94, fn_80056DBC, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD50 = {0, 0, fn_80056D6C, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD64 = {0, 0, fn_80056D1C, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD78 = {0, 0, fn_80056CCC, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DD8C = {0, 0, fn_80056C7C, 0,
                                                 UnkStartupFloat_800E2570(2000.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DDA0 = {0, 0, fn_80056C2C, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DDB4 = {0, 0, fn_80056BDC, 0,
                                                 UnkStartupFloat_800E2570(300.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DDC8 = {0, 0, fn_80056B8C, 0,
                                                 UnkStartupFloat_800E2570(1500.0f).value};
extern const UnkFactory_8051DDC8 lbl_8051DDDC = {0, 0, fn_80056B3C, 0,
                                                 UnkStartupFloat_800E2570(1500.0f).value};

extern "C" {

void fn_80056EE8() {
    fn_8006B50C(0x2E, 0);
}

void fn_80056EC0() {
    fn_8006B50C(0x2F, 0);
}

void fn_80056E98() {
    fn_8006B50C(0x2F, 0);
}

void fn_80056E94() {}

/* Each factory creates a self-owning Homing bullet registered with BulletManagerTask by
 * BulletBase's constructor. */
void fn_80056E4C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 0, 300.0f);
}

void fn_80056E04(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 1, 300.0f);
}

void fn_80056DBC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 1, 300.0f);
}

void fn_80056D6C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 2, lbl_8051DD50.field_0x10);
}

void fn_80056D1C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 2, lbl_8051DD64.field_0x10);
}

void fn_80056CCC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 3, lbl_8051DD78.field_0x10);
}

void fn_80056C7C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 4, lbl_8051DD8C.field_0x10);
}

void fn_80056C2C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 5, lbl_8051DDA0.field_0x10);
}

void fn_80056BDC(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 6, lbl_8051DDB4.field_0x10);
}

void fn_80056B8C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 1, lbl_8051DDC8.field_0x10);
}

void fn_80056B3C(const UnkParams_80051D10 *params) {
    new Weapon::Bullet::Homing(*params, 7, lbl_8051DDDC.field_0x10);
}
}
