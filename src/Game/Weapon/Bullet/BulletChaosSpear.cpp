/* Weapon::Bullet::ChaosSpear::ChaosSpear (class name from RTTI): the spear that the chaos spear gun
 * fires. File name inferred from the class. Method names marked "(name inferred)" in the header are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The attack object's two callbacks are boost::function objects built with
 * boost::bind(&ChaosSpear::OnHitBefore, this, _1) and the same for OnHitAfter; their manager,
 * invoker and copy functions come from the boost headers. */
#include "Game/Weapon/Bullet/BulletChaosSpear.h"
#include "Game/Weapon/Bullet/BulletUtility.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Player/SuperShadowEffectId.h"
#include "Game/Weapon/WeaponEffect.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Effect::System::EffectElement;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;

/* The spear's speed, which is also stored in m_speed of the attack callback's parameter, and the
 * distance after which it destroys itself (names inferred). */
static const float s_speed = MetersToUnits(50.0f);
static const float s_range = MetersToUnits(40.0f);

static Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                    float dt);

namespace Weapon {
namespace Bullet {
namespace ChaosSpear {

ChaosSpear::ChaosSpear(const BulletParam &params, float charge,
                       const boost::shared_ptr<Effect::PJS::Launcher> &launcher)
    : BulletBase(params), m_launcher(launcher), m_charge(charge) {
    m_motion = InitMotion(params, s_speed);

    if (m_charge >= 0.9995f) {
        m_charge = 1.0f;
        m_fullCharge = true;
    } else {
        m_fullCharge = false;
    }

    m_damage = 14.0f * m_charge + 6.0f;

    m_attack =
        CreateAttack(params.m_side, params.m_owner,
                     AttackCallback(boost::bind(&ChaosSpear::OnHitBefore, this, _1)),
                     AttackCallback(boost::bind(&ChaosSpear::OnHitAfter, this, _1)), m_damage);

    StartEffect();
}

ChaosSpear::~ChaosSpear() {
    if (m_attack) {
        m_attack.reset();
    }

    StopEffect();
}

void ChaosSpear::Update(float dt) {
    Weapon::Bullet::BulletPosition motion = AdvanceMotion(m_motion, dt);

    m_distance += Distance(motion.position, m_motion.position);

    BulletHit hit = TestHit(m_cullingGroup, &m_motion.position, &motion.position, m_attack);

    if (hit.m_isHit) {
        PlayHitEffect(hit);
        motion.position = hit.m_position;
    }

    m_motion = motion;
    UpdateEffectMatrix();

    if (hit.m_isHit || m_distance >= s_range) {
        delete this;
    }
}

} // namespace ChaosSpear
} // namespace Bullet
} // namespace Weapon

/* Returns motion with its position moved by velocity * dt (name inferred). The original has local
 * copies of the same function in three other files (USA (GUPE8P) 0x800561E4, 0x80059F5C and
 * 0x80220B94). Like every definition in this file it is placed by the reverse address order:
 * the original object has it between PlayHitEffect and Update. This is that order, not a matching
 * workaround. Measured: defined at the top of the file, or as a static inline function in a
 * header, it is emitted after Update instead. The namespaces are closed around it because its
 * symbol is at global scope. */
static Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                    float dt) {
    return Weapon::Bullet::BulletPosition(motion.position + motion.velocity * dt, motion.velocity,
                                          motion.rotation);
}

namespace Weapon {
namespace Bullet {
namespace ChaosSpear {

void ChaosSpear::PlayHitEffect(const BulletHit &hit) {
    m_launcher->LaunchAtDirection(&hit.m_position, &hit.m_normal,
                                  m_fullCharge ? SUPER_SHADOW_EFFECT_CSHIT_MAX
                                               : SUPER_SHADOW_EFFECT_CSHIT,
                                  GetTimeScaleSource(m_owner));
}

void ChaosSpear::StartEffect() {
    int id;

    if (m_fullCharge) {
        m_effectScale = 1.0f;
        id = SUPER_SHADOW_EFFECT_CHAOS_SPEAR_MAX;
    } else {
        m_effectScale = 1.0f + m_charge;
        id = SUPER_SHADOW_EFFECT_CHAOS_SPEAR;
    }

    m_effect = m_launcher->Launch(id, GetTimeScaleSource(m_owner));
    UpdateEffectMatrix();
}

void ChaosSpear::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void ChaosSpear::UpdateEffectMatrix() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());

    if (effect) {
        Matrix34 matrix(Matrix34::Translation(m_motion.position));

        Angle2 angles = ZAxisToAngles(-m_motion.velocity);

        matrix.RotateX(angles.x);
        matrix.RotateY(angles.y);
        matrix.Scale(m_effectScale, m_effectScale, m_effectScale);
        effect->SetBaseMatrix(matrix);
    }
}

void ChaosSpear::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_motion.velocity.Normalized();
    param.m_speed = s_speed;
}

void ChaosSpear::OnHitAfter(AttackCallbackParam &param) {
    m_attack->AddHit(param.m_defender);

    /* The spear's test passes its BulletHit as the payload. */
    BulletHit *result = static_cast<BulletHit *>(param.m_payload);

    result->m_attackResult = param.m_result;
    /* An object that ignores the attack does not stop the spear. */
    switch (param.m_result) {
    case ATTACK_RESULT_DAMAGED:
    case ATTACK_RESULT_BLOCKED:
    case ATTACK_RESULT_DESTROYED:
        result->m_isHit = true;
        break;
    case ATTACK_RESULT_IGNORED:
        break;
    }
}

float GetRange() {
    return s_range;
}

void Create(const BulletParam &params, float charge,
            const boost::shared_ptr<Effect::PJS::Launcher> &launcher) {
    new ChaosSpear(params, charge, launcher);
}

} // namespace ChaosSpear
} // namespace Bullet
} // namespace Weapon
