/* Weapon::Bullet::Ring (class name from RTTI; USA (GUPE8P) 0x800593E8..0x8005A228). File name
 * inferred from the class. Member names and non-virtual method names are inferred from the bodies.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Weapon/Bullet/BulletRing.h"
#include "Game/Weapon/Bullet/BulletUtility.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* Bullet speed and collision radius (names inferred). */
static const float s_speed = MetersToUnits(10.0f);
static const float s_radius = MetersToUnits(2.0f);

namespace Weapon {
namespace Bullet {

Ring::Ring(const BulletParam &params, int effectId, float damage, float range)
    : BulletBase(params), m_range(range) {
    m_motion = InitMotion(params, s_speed);
    SetupCollision(params.m_side, params.m_owner, damage);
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
    m_distance += Distance(motion.position, m_motion.position);
    UpdateCollision(m_motion.position, motion.position);
    m_motion = motion;
    UpdateEffect();

    if (m_distance >= m_range) {
        delete this;
    }
}

void Ring::PlayHitEffect() {
    PlayEffect(m_motion.position, -m_motion.velocity.Normalized(), COMMON_EFFECT_HIT_BKRING,
               m_owner);
}

void Ring::StartEffect(int effectId) {
    m_effect = PlayEffect(m_motion.position, m_motion.velocity, effectId, m_owner);
}

void Ring::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void Ring::UpdateEffect() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect && !effect->IsActive()) {
        m_effect.reset();
    } else if (effect) {
        effect->SetBasePosition(m_motion.position);
        Vector3 rot(m_motion.rotation.x, m_motion.rotation.y, m_motion.rotation.z);
        effect->SetBaseRotation(rot);
    }
}

void Ring::SetupCollision(Side::Id side, boost::weak_ptr<CharInfo> owner, float damage) {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    Angle2 angles = ForwardToAngles(m_motion.velocity);

    m_colli = manager->CreateCylinder(g_zeroVector, 0.0f, s_radius, Angle3(angles, 0.0f),
                                      ROTATE_ORDER_XYZ, 0x40000, m_cullingGroup, 0, owner,
                                      g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_attack = manager->CreateAttack(m_colli);

    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack) {
        attack->SetAttack(ATTACK_LEVEL_5, damage, ATTACK_KIND_BULLET,
                          AttackCallback(boost::bind(&Ring::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&Ring::OnHitAfter, this, _1)));
        attack->m_owner = owner;
    }
    UpdateCollision(m_motion.position, m_motion.position);
}

void Ring::UpdateCollision(const Vector3 &from, const Vector3 &to) {
    if (m_colli) {
        Vector3 mid((from + to) * 0.5f);
        float len = Distance(from, to);
        m_colli->SetPosition(mid);
        m_colli->SetSize(s_radius, 0.0f, 0.5f * len, static_cast<u32>(-2));
    }
}

void Ring::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = s_speed;
}

void Ring::OnHitAfter(AttackCallbackParam &param) {
    /* An object that ignores the attack does not stop the ring. */
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_BLOCKED:
    case ATTACK_RESULT_DESTROYED:
        m_hit = true;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

static void InitializeRingShotBullet() {}
static void FinalizeRingShotBullet() {}

static void CreateRingShotBullet(const BulletParam &params) {
    new Ring(params, COMMON_EFFECT_BK_RINGSHOT, 4.0f, MetersToUnits(40.0f));
}

} // namespace Bullet
} // namespace Weapon

const Weapon::Bullet::Description g_ringShotBulletDescription = {
    Weapon::Bullet::InitializeRingShotBullet,
    Weapon::Bullet::FinalizeRingShotBullet,
    Weapon::Bullet::CreateRingShotBullet,
    0,
    MetersToUnits(40.0f),
};
