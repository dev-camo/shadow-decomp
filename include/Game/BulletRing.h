#ifndef GAME_BULLETRING_H
#define GAME_BULLETRING_H

#include "Game/BulletBase.h"
#include "Game/UnkParams_80051D10.h"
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
 * base): the ring bullet created by the bullet factory at lbl_8051DEB0. It flies along its motion
 * with a CharaColliBase probe/attack object and an effect, and destroys itself in Update once an
 * attack hit of kind 1, 3 or 5 has set m_hit or once m_distance reaches m_range. Member names and
 * non-virtual method names are inferred from the bodies. */
class Ring : public BulletBase {
  public:
    Ring(const UnkParams_80051D10 &params, float attackPower, float range, int effectId);
    virtual ~Ring();
    virtual void Update(float dt);

    /* Returns motion with its position moved by velocity * dt (name inferred). */
    Weapon::Bullet::BulletPosition AdvanceMotion(const Weapon::Bullet::BulletPosition &motion,
                                                 float dt);
    /* Launches the hit effect (id 0x126) along the negated normalised velocity (name inferred). */
    void PlayHitEffect();
    /* Launches the flight effect effectId and stores its weak reference in m_effect (name
     * inferred). */
    void StartEffect(int effectId);
    /* When m_effect has not expired, requests its stop and resets m_effect (name inferred). */
    void StopEffect();
    /* Updates the effect position and rotation while it is still active, or resets m_effect when
     * flag bit 0 is clear (name inferred). */
    void UpdateEffect();
    /* Creates the bullet's collision probe and attack object and installs the two callbacks (name
     * inferred). arg0 is unused (the constructor passes params.field_0x34, while the body passes
     * BulletBase::field_0x34 to CreateCylinder as the group). */
    void SetupCollision(int arg0, boost::weak_ptr<CharInfo> owner, float attackPower);
    /* Moves m_colli to the midpoint of from and to and sets its Z half-length to half the step
     * length (name inferred). */
    void UpdateCollision(const Vector3 &from, const Vector3 &to);
    /* Attack callbacks installed on m_attack (names inferred). The first writes the normalised
     * velocity to param.field_0x34 and the bullet speed to param.field_0x4C; the second sets
     * m_hit for attack kinds 1, 3 and 5. */
    void OnAttackCallback0(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnAttackCallback1(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* Factory entry hooks referenced by lbl_8051DEB0 (Create inferred; empty hooks keep placeholder
     * names). */
    static void Create(const UnkParams_80051D10 *params);
    static void fn_80059434();
    static void fn_80059438();

    /* 0x3C */ float m_range;
    /* 0x40 */ bool m_hit;
    /* 0x44 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x4C */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> m_attack;
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(Weapon::Bullet::Ring, 0x5C);

} // namespace Bullet
} // namespace Weapon

#endif
