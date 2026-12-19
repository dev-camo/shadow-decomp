/* Weapon::Bullet::Ring (class name from RTTI; USA (GUPE8P) 0x800593E8..0x8005A228). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BulletRing.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8005E418.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Bullet speed and collision radius (names inferred).
 * Matching workaround: the original sets these floats with a start-up function in .ctors (a
 * constant initialiser would be emitted as initialised .sdata data instead).
 * UnkStartupFloat_800E2570 stands in for the original initialiser expression. Revisit when the
 * original initialiser is found. */
static const float s_speed = UnkStartupFloat_800E2570(100.0f).value;
static const float s_radius = UnkStartupFloat_800E2570(20.0f).value;

namespace Weapon {
namespace Bullet {

Ring::Ring(const UnkParams_80051D10 &params, float attackPower, float range, int effectId)
    : BulletBase(params), m_range(range) {
    m_motion = fn_8005A228(params, s_speed);
    SetupCollision(params.field_0x34, params.m_owner, attackPower);
    StartEffect(effectId);
    m_hit = false;
}

Ring::~Ring() {
    StopEffect();
}

Weapon::Bullet::BulletPosition Ring::AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                   float dt) {
    return Weapon::Bullet::BulletPosition(motion.position + motion.velocity * dt, motion.velocity,
                                          motion.rotation);
}

void Ring::Update(float dt) {
    if (m_hit) {
        PlayHitEffect();
        delete this;
        return;
    }

    Weapon::Bullet::BulletPosition motion = AdvanceMotion(m_motion, dt);
    m_distance += fn_8040D1B4(&motion.position, &m_motion.position);
    UpdateCollision(m_motion.position, motion.position);
    m_motion = motion;
    UpdateEffect();

    if (m_distance >= m_range) {
        delete this;
    }
}

void Ring::PlayHitEffect() {
    fn_8005E32C(m_motion.position, fn_80016284(fn_8040CEE8(m_motion.velocity)), 0x126, m_owner);
}

void Ring::StartEffect(int effectId) {
    m_effect = fn_8005E32C(m_motion.position, m_motion.velocity, effectId, m_owner);
}

void Ring::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void Ring::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect.get() != 0 && !effect->HasFlags(1)) {
        m_effect.reset();
    } else if (effect.get() != 0) {
        fn_80425E4C(effect.get(), m_motion.position);
        Fn8040Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        fn_80425D94(effect.get(), rot);
    }
}

void Ring::SetupCollision(int arg0, boost::weak_ptr<CharInfo> owner, float attackPower) {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    Fn8040Vector2 angles = fn_8040F760(m_motion.velocity);

    m_colli = fn_800C7B4C(world, lbl_805E07A0, UnkRotation3(angles.x, angles.y, 0.0f), 0, 0x40000,
                          field_0x34, 0, boost::weak_ptr<CharInfo>(owner), &lbl_805E07A0,
                          &lbl_805E07B8, 0, 0.0f, s_radius);
    m_attack = fn_800C4374(world, m_colli);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack.get() != 0) {
        attack->fn_80054DD0(5, attackPower, 0x40,
                            AttackCallback(boost::bind(&Ring::OnAttackCallback0, this, _1)),
                            AttackCallback(boost::bind(&Ring::OnAttackCallback1, this, _1)));
        attack->m_owner = owner;
    }
    UpdateCollision(m_motion.position, m_motion.position);
}

void Ring::UpdateCollision(const Fn8040Vector3 &from, const Fn8040Vector3 &to) {
    if (m_colli.get() != 0) {
        Fn8040Vector3 mid((from + to) * 0.5f);
        float len = fn_8040D1B4(&from, &to);
        m_colli->SetPosition(mid);
        m_colli->SetSize(s_radius, static_cast<u32>(-2), 0.0f, 0.5f * len);
    }
}

void Ring::OnAttackCallback0(AttackCallbackParam &param) {
    param.field_0x34 = fn_8040CEE8(m_motion.velocity);
    param.field_0x4C = s_speed;
}

void Ring::OnAttackCallback1(AttackCallbackParam &param) {
    /* All nine cases (0..8) are listed so MWCC emits the original 9-entry jump table. */
    switch (param.field_0x54) {
    case 1:
    case 3:
    case 5:
        m_hit = true;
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

void Ring::fn_80059438() {}

void Ring::fn_80059434() {}

void Ring::Create(const UnkParams_80051D10 *params) {
    /* BulletBase registers the bullet with BulletManagerTask, and Update deletes it on hit or
     * range exhaustion, so the allocated object owns itself. */
    new Ring(*params, 4.0f, 400.0f, 0x123);
}

} // namespace Bullet
} // namespace Weapon

/* Bullet table entry for Weapon::Bullet::Ring.
 * Matching workaround: the original stores 400.0f at 0x10 with the unit's start-up function in
 * .ctors (a constant initialiser gives no store). UnkStartupFloat_800E2570 stands in for the
 * original initialiser expression, as in BulletLaser.cpp and BulletSatelliteLaser.cpp. Revisit
 * when the original initialiser is found. */
UnkFactory_8051DDC8 lbl_8051DEB0 = {
    Weapon::Bullet::Ring::fn_80059438,      Weapon::Bullet::Ring::fn_80059434,
    Weapon::Bullet::Ring::Create,           0,
    UnkStartupFloat_800E2570(400.0f).value,
};
