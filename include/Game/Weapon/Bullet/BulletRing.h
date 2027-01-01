#ifndef GAME_WEAPON_BULLET_BULLETRING_H
#define GAME_WEAPON_BULLET_BULLETRING_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
class CharaColliAttack;
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace Weapon {
namespace Bullet {

/* Weapon::Bullet::Ring (class name from RTTI, with Weapon::Bullet::BulletBase as its only direct
 * base): the bullet of the RingShot. It flies along its motion with a collision object, an attack
 * object and an effect, and destroys itself in Update once a hit has set m_hit or once m_distance
 * reaches m_range. Member names and non-virtual method names are inferred from the bodies. */
class Ring : public BulletBase {
  public:
    Ring(const BulletParam &params, int effectId, float damage, float range);
    virtual ~Ring();
    virtual void Update(float dt);

    /* Returns motion with its position moved by velocity * dt (name inferred). */
    Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                 float dt);
    /* Launches COMMON_EFFECT_HIT_BKRING along the negated normalised velocity (name inferred). */
    void PlayHitEffect();
    /* Launches the flight effect effectId and stores its weak reference in m_effect (name
     * inferred). */
    void StartEffect(int effectId);
    /* When m_effect has not expired, requests its stop and resets m_effect (name inferred). */
    void StopEffect();
    /* Updates the effect position and rotation while it is still active, or resets m_effect when
     * flag bit 0 is clear (name inferred). */
    void UpdateEffect();
    /* Creates the bullet's collision object and attack object and installs the two callbacks (name
     * inferred). side is unused: the body passes m_cullingGroup to CreateCylinder. */
    void SetupCollision(Side::Id side, boost::weak_ptr<CharInfo> owner, float damage);
    /* Moves m_colli to the midpoint of from and to and sets its Z half-length to half the step
     * length (name inferred). */
    void UpdateCollision(const Vector3 &from, const Vector3 &to);
    /* The callbacks of m_attack (names inferred). OnHitBefore writes the normalised velocity to
     * param.m_direction and the bullet speed to param.m_speed; OnHitAfter sets m_hit for
     * ATTACK_RESULT_DAMAGED, ATTACK_RESULT_DESTROYED and ATTACK_RESULT_BLOCKED. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x3C */ float m_range;
    /* 0x40 */ bool m_hit;
    /* 0x44 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x4C */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF_GC(Weapon::Bullet::Ring, 0x5C);
CHECK_SIZEOF_PS2(Weapon::Bullet::Ring, 0x80);

} // namespace Bullet
} // namespace Weapon

#endif
