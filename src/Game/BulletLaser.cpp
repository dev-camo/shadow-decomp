/* Laser (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct base): the shot
 * of the laser weapons. The file name and unnamed namespace come from the RTTI name
 * "@unnamed@BulletLaser_cpp@::Laser". The shot flies along its motion with an attack object and
 * an effect, plays a hit effect where it hits and, for hits that reflect it, either passes the hit
 * to the parameters' motion callback or reflects its velocity off the hit's normal. Member names
 * and the names of the methods other than the destructor and Update are inferred. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack object's two callbacks are boost::function objects built with
 * boost::bind(&Laser::OnAttackCallback0, this, _1) and the same for OnAttackCallback1; their
 * manager, invoker and copy functions come from the boost headers. */
#include "Game/BulletBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/EffectElement.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

static UnkBulletMotion_80052390 AdvanceMotion(const UnkBulletMotion_80052390 &motion, float dt);

/* The 0x84-byte record that a hit passes to the parameters' motion callback (placeholder name;
 * the original type is unknown; built at USA (GUPE8P) 0x80220D24): the hit result, the shot's
 * motion before the step, and that motion moved to the hit's position. Its constructor
 * (0x80220F14) copies the three, and its destructor (0x80220EC8) destroys the hit result. */
struct UnkLaserHit_80220F14 {
    UnkLaserHit_80220F14(const UnkResult_80051B58 &hit, const UnkBulletMotion_80052390 &motion,
                         const UnkBulletMotion_80052390 &next)
        : hit(hit), motion(motion), next(next) {}

    /* 0x00 */ UnkResult_80051B58 hit;
    /* 0x3C */ UnkBulletMotion_80052390 motion;
    /* 0x60 */ UnkBulletMotion_80052390 next;
};
CHECK_SIZEOF(UnkLaserHit_80220F14, 0x84);

namespace {

/* One entry per laser type (names inferred from their uses). */
struct LaserTypeInfo {
    /* Passed as fn_8005A300's last argument. */
    /* 0x00 */ float field_0x0;
    /* The speed of the motion, also stored in field_0x4C of the attack callback's parameters. */
    /* 0x04 */ float speed;
    /* The distance after which the shot destroys itself. */
    /* 0x08 */ float range;
    /* The number of reflecting hits that destroys the shot. */
    /* 0x0C */ int maxReflections;
    /* The effect that follows the shot. */
    /* 0x10 */ int effectId;
    /* The effect requested at a hit; none when negative. */
    /* 0x14 */ int hitEffectId;
    /* The kind passed to fn_802B3FE8 at a hit. */
    /* 0x18 */ int hitKind;
};
CHECK_SIZEOF(LaserTypeInfo, 0x1C);

class Laser : public Weapon::Bullet::BulletBase {
  public:
    Laser(const UnkParams_80051D10 &params, int type);
    virtual ~Laser();
    /* Moves the motion by velocity * dt, adds the step's length to m_distance and tests the
     * attack along the step with fn_8005A9D0, which stops at the first hit. At any hit (the
     * result's field_0x34) it requests the hit effects and takes the previous motion moved to the
     * hit's position. When the result's field_0x35 is also set, the hit counts against
     * maxReflections and destroys the shot when that is reached. For every hit that remains, the
     * new motion comes from the motion callback when it is set; otherwise the velocity is
     * reflected off the hit's normal (field_0xC). The effect is then restarted along the new
     * velocity, and only for field_0x35 is the attack object recreated. The shot is destroyed
     * once m_distance reaches m_range. */
    virtual void Update(float dt);

    /* Requests the type's hit effect, when it has one, at the hit's position along its normal,
     * and passes the type's hitKind and the hit to fn_802B3FE8, which may request another. */
    void PlayHitEffect(const UnkResult_80051B58 &hit);
    /* Creates the attack object with the two callbacks and the type's field_0x0. The callbacks
     * hold this raw Laser pointer: the shot must stay alive while the attack object can run
     * them. */
    void StartAttack();
    /* Stops the current effect and requests effect id at the motion's position along its
     * velocity, keeping the returned weak reference. The effect keeps the time-scale float that
     * fn_8005E32C takes from m_owner, which must stay alive while the effect is updated. */
    void StartEffect(int id);
    /* When the effect has not expired, requests its stop and releases it. */
    void StopEffect();
    /* While the effect locks: when it is no longer active, releases it; otherwise moves it to the
     * motion's position and rotation. */
    void UpdateEffect();
    /* The two callbacks the attack object is created with, in the order of fn_8005A300's
     * callback0 and callback1. The first stores the normalised velocity in the parameters'
     * field_0x34 and the type's speed in field_0x4C. The second passes a copy of the parameters'
     * field_0x8 to fn_800532F8 of the attack object when there is one, copies the attack kind
     * field_0x54 to the result's field_0x38 and, for kinds 1, 3 and 5, sets the result's
     * field_0x34 to 1. */
    void OnAttackCallback0(AttackCallbackParam &param);
    void OnAttackCallback1(AttackCallbackParam &param);

    /* The creation functions of the five records lbl_80546018 to lbl_80546068, for types 0 to 4:
     * each allocates a Laser of its type with params. */
    static void CreateType0(const UnkParams_80051D10 *params);
    static void CreateType1(const UnkParams_80051D10 *params);
    static void CreateType2(const UnkParams_80051D10 *params);
    static void CreateType3(const UnkParams_80051D10 *params);
    static void CreateType4(const UnkParams_80051D10 *params);

    /* The type's range, copied by the constructor. */
    /* 0x3C */ float m_range;
    /* The index into s_types, 0 to 4: only the creation functions construct a Laser, and nothing
     * checks the index. */
    /* 0x40 */ int m_type;
    /* The number of reflecting hits so far. */
    /* 0x44 */ int m_reflections;
    /* 0x48 */ boost::shared_ptr<CharaColliAttack> m_attack;
    /* 0x50 */ boost::weak_ptr<EffectElement> m_effect;
    /* A copy of the parameters' field_0x38. */
    /* 0x58 */ UnkMotionCallback_80051EB4 m_callback;
};
CHECK_SIZEOF(Laser, 0x64);

/* Matching workaround: the original sets these floats with a start-up function in .ctors, and
 * nothing reads them (USA (GUPE8P) 0x805EFDA4-0x805EFDB0); their values are the speeds of types
 * 0 to 3. UnkStartupFloat_800E2570 stands in for the original initialiser expression and gives
 * that start-up function. Revisit when the original initialiser is found. */
const float s_speed0 = UnkStartupFloat_800E2570(1000.0f).value;
const float s_speed1 = UnkStartupFloat_800E2570(500.0f).value;
const float s_speed2 = UnkStartupFloat_800E2570(1000.0f).value;
const float s_speed3 = UnkStartupFloat_800E2570(300.0f).value;

/* Matching workaround: the original's start-up function stores each speed and range into the
 * table, whose other words are initialised data; UnkStartupFloat_800E2570 stands in for the
 * original initialiser expression of the ranges, as for the speeds above. Revisit when the
 * original initialiser is found. */
const LaserTypeInfo s_types[5] = {
    {3.0f, s_speed0, UnkStartupFloat_800E2570(300.0f).value, 0, 0x19F, 0x1A3, 3},
    {4.0f, s_speed1, UnkStartupFloat_800E2570(400.0f).value, 0, 0x1AB, 0x1AC, 4},
    {5.0f, s_speed2, UnkStartupFloat_800E2570(800.0f).value, 2, 0x1A1, 0x1A4, 5},
    {6.0f, s_speed3, UnkStartupFloat_800E2570(800.0f).value, 10, 0x1F4, 0x201, 0},
    {10.0f, s_speed3, UnkStartupFloat_800E2570(800.0f).value, 10, 0x1F4, 0x301, 0},
};

} // namespace

namespace {

Laser::Laser(const UnkParams_80051D10 &params, int type) : BulletBase(params), m_type(type) {
    const LaserTypeInfo &info = s_types[m_type];

    m_range = info.range;
    m_motion = fn_8005A228(params, info.speed);
    m_callback = params.field_0x38;
    m_reflections = 0;

    StartEffect(info.effectId);
    StartAttack();

    /* fn_8005B1F8 tests the segment from the line point nearest the owner's position to the
     * muzzle (params.field_0x10); its result is empty when the owner has expired. A hit there
     * destroys the shot at once. */
    UnkResult_80051B58 hit = fn_8005B1F8(params, field_0x34, m_attack);

    if (hit.field_0x34) {
        PlayHitEffect(hit);
        /* Nothing holds the shot yet: the creation functions discard the pointer that new returns,
         * so the constructor may destroy it. */
        delete this;
        return;
    }
}

Laser::~Laser() {
    StopEffect();
}

} // namespace

/* Residual (NonMatching): the original (USA (GUPE8P) 0x80220E88) saves r31 and copies the result
 * pointer into it before it loads the function's manager; this compiles the load first, ahead
 * of both, since the scheduler puts the load, compare and branch chain ahead of the copy in the
 * same block. Three of the 16 words differ (0x80220E94-0x80220E9C); the instructions, registers,
 * branch targets and size (0x40) are the same. The if/else, conditional-operator, empty(),
 * operator! and safe-bool forms all compile to the same order. The rest of the object agrees:
 * the other 45 functions match. What the compiled object has beyond the original's is all
 * discarded by the linker: 60 weak functions and a local shared_ptr constructor (0xFB4 bytes of
 * .text), and unreferenced locals (0xCA bytes of .rodata, 0x20 of .sdata, eight .sbss bytes,
 * with their alignment). .data has the original's size and bytes; the linker resolves its five
 * weak vtables to earlier copies and keeps the bytes in place. Linked in place of the original,
 * the unit's sections differ from the USA DOL only in those three words. */
inline UnkBulletMotion_80052390 UnkMotionCallback_80051EB4::Call(const UnkLaserHit_80220F14 &hit) const {
    if (function.empty()) {
        return UnkBulletMotion_80052390();
    }
    return function(hit);
}

namespace {

void Laser::Update(float dt) {
    UnkBulletMotion_80052390 next = AdvanceMotion(m_motion, dt);

    m_distance += fn_8040D1B4(&next.position, &m_motion.position);

    {
        UnkResult_80051B58 hit =
            fn_8005A9D0(field_0x34, &m_motion.position, &next.position, m_attack, true);

        if (hit.field_0x34) {
            PlayHitEffect(hit);
            next = m_motion;
            next.position = hit.field_0x0;

            if (hit.field_0x35) {
                m_reflections++;
                if (m_reflections >= s_types[m_type].maxReflections) {
                    delete this;
                    return;
                }
            }

            if (m_callback.IsSet()) {
                next = m_callback.Call(UnkLaserHit_80220F14(hit, m_motion, next));
            } else {
                /* The reflection is exact only for a unit normal; nothing normalises the hit's
                 * normal here. */
                const Fn8040Vector3 &normal = hit.field_0xC;
                next.velocity =
                    m_motion.velocity - normal * Dot(m_motion.velocity, normal) * 2.0f;
            }

            m_motion = next;
            UpdateEffect();

            next.rotation = fn_800576CC(fn_8040F760(fn_80016284(next.velocity)));
            StartEffect(s_types[m_type].effectId);

            if (hit.field_0x35) {
                StartAttack();
            }
        }
    }

    m_motion = next;
    UpdateEffect();

    if (m_distance >= m_range) {
        delete this;
    }
}

} // namespace

/* Returns motion with its position moved by velocity * dt (name inferred). The original has local
 * copies of the same function in three other files (USA (GUPE8P) 0x800561E4, 0x80059F5C and
 * 0x802F1F48, the last in BulletChaosSpear.cpp). As there, it is defined between Update and
 * PlayHitEffect, which places it between them in the object, and its symbol is at global scope,
 * so the namespace is closed around it. */
static UnkBulletMotion_80052390 AdvanceMotion(const UnkBulletMotion_80052390 &motion, float dt) {
    return UnkBulletMotion_80052390(motion.position + motion.velocity * dt, motion.velocity,
                                    motion.rotation);
}

namespace {

void Laser::PlayHitEffect(const UnkResult_80051B58 &hit) {
    if (s_types[m_type].hitEffectId >= 0) {
        fn_8005E32C(&hit.field_0x0, &hit.field_0xC, s_types[m_type].hitEffectId, m_owner);
    }
    fn_802B3FE8(s_types[m_type].hitKind, hit);
}

void Laser::StartAttack() {
    const LaserTypeInfo &info = s_types[m_type];

    m_attack = fn_8005A300(field_0x28, m_owner,
                           AttackCallback(boost::bind(&Laser::OnAttackCallback0, this, _1)),
                           AttackCallback(boost::bind(&Laser::OnAttackCallback1, this, _1)),
                           info.field_0x0);
}

void Laser::StartEffect(int id) {
    StopEffect();
    m_effect = fn_8005E32C(&m_motion.position, &m_motion.velocity, id, m_owner);
}

void Laser::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void Laser::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());

    if (effect.get() != 0) {
        if (!effect->HasFlags(Effect::System::ELEMENT_ACTIVE)) {
            m_effect.reset();
        } else {
            fn_80425E4C(effect.get(), &m_motion.position);
            fn_80425D94(effect.get(), Fn8040Vector3(m_motion.rotation.x, m_motion.rotation.y,
                                                    m_motion.rotation.z));
        }
    }
}

void Laser::OnAttackCallback0(AttackCallbackParam &param) {
    param.field_0x34 = fn_8040CEE8(m_motion.velocity);
    param.field_0x4C = s_types[m_type].speed;
}

void Laser::OnAttackCallback1(AttackCallbackParam &param) {
    if (m_attack.get() != 0) {
        m_attack->fn_800532F8(param.field_0x8);
    }

    /* The laser's attack test passes its result object as the payload, used without a check. */
    UnkResult_80051B58 *result = static_cast<UnkResult_80051B58 *>(param.field_0x58);

    result->field_0x38 = param.field_0x54;
    /* Matching workaround: the explicit empty case 8 is inferred, as in BulletChaosSpear.cpp: the
     * original's jump table (USA (GUPE8P) 0x80546098) has nine entries, 0 to 8, and without the
     * label this compiler tests the kinds with compares and emits no table. Revisit when another
     * form that reproduces the table is found. */
    switch (param.field_0x54) {
    case 1:
    case 3:
    case 5:
        result->field_0x34 = 1;
        break;
    case 8:
        break;
    }
}

void Laser::CreateType0(const UnkParams_80051D10 *params) {
    new Laser(*params, 0);
}

void Laser::CreateType1(const UnkParams_80051D10 *params) {
    new Laser(*params, 1);
}

void Laser::CreateType2(const UnkParams_80051D10 *params) {
    new Laser(*params, 2);
}

void Laser::CreateType3(const UnkParams_80051D10 *params) {
    new Laser(*params, 3);
}

void Laser::CreateType4(const UnkParams_80051D10 *params) {
    new Laser(*params, 4);
}

} // namespace

/* Entries of the bullet table for the five laser types.
 * Matching workaround: as for the table above, the original stores each record's range at 0x10
 * with the unit's start-up function. Revisit when the original initialiser is found. */
UnkFactory_8051DDC8 lbl_80546018 = {
    0, 0, Laser::CreateType0, 0, UnkStartupFloat_800E2570(300.0f).value,
};
UnkFactory_8051DDC8 lbl_8054602C = {
    0, 0, Laser::CreateType1, 0, UnkStartupFloat_800E2570(400.0f).value,
};
UnkFactory_8051DDC8 lbl_80546040 = {
    0, 0, Laser::CreateType2, 0, UnkStartupFloat_800E2570(800.0f).value,
};
UnkFactory_8051DDC8 lbl_80546054 = {
    0, 0, Laser::CreateType3, 0, UnkStartupFloat_800E2570(800.0f).value,
};
UnkFactory_8051DDC8 lbl_80546068 = {
    0, 0, Laser::CreateType4, 0, UnkStartupFloat_800E2570(800.0f).value,
};
