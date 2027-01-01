#ifndef GAME_WEAPON_WEAPONCHAOSSPEAR_H
#define GAME_WEAPON_WEAPONCHAOSSPEAR_H

#include "Game/Effect/EffectLauncherPJS.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Weapon/WeaponGunBase.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Weapon {
namespace ChaosSpear {

/* Weapon::ChaosSpear::ChaosSpear (class name from RTTI, with Weapon::WeaponGunBase as its only
 * direct base): the gun whose charge fires a Weapon::Bullet::ChaosSpear::ChaosSpear. The charge
 * starts with StartCharge, grows by dt in every update up to 3 and is fired by ShootCharged. When
 * the owner locks at the start of the charge, a charge effect is requested with m_matrix as its
 * matrix source; each update refreshes m_matrix from the owner only while the owner locks. Member
 * names and the names of the non-virtual methods are inferred from the code. */
class ChaosSpear : public WeaponGunBase {
  public:
    ChaosSpear(const boost::weak_ptr<CharInfo> &owner);
    virtual ~ChaosSpear();
    /* Updates the base, grows the charge while charging and, when the owner locks, updates
     * m_matrix. */
    virtual void Update(float dt);
    /* Returns Weapon::Bullet::ChaosSpear::GetRange (a value of the bullet's file). */
    virtual float GetRange();
    /* Returns (0, 0, -3.1875). */
    virtual Vector3 GetGripOffset();
    /* Return 1 and 0. */
    virtual float GetShootReaction();
    virtual float GetShootBrake();
    /* Do nothing and return -1. */
    virtual float Shoot(const Vector3 &shooterVelocity);
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target);
    /* Fires the charged spear and ends the charge; returns 0. */
    virtual float ShootCharged(const Vector3 &shooterVelocity);
    /* Starts the charge, requests SE_ZH047_CHAOSSPEAR2 (PlayLoop) and, when the owner locks,
     * requests the charge effect. */
    virtual void StartCharge();
    /* Ends the charge without firing and stops its sound and effect. */
    virtual void StopCharge();

    /* Stops the charge effect when it still exists and releases it (name inferred). */
    void StopEffect();
    /* When the owner locks, requests the charge effect (SUPER_SHADOW_EFFECT_CSCHARGE) at m_matrix
     * through Effect::PJS::Launcher::LaunchFollowingMatrix (name inferred). */
    void StartEffect();
    /* Sets m_matrix to the owner's position and rotation when the owner locks (name inferred). */
    void UpdateMatrix();

    /* The launcher of Super Shadow's effects. */
    /* 0x3C */ boost::shared_ptr<Effect::PJS::Launcher> m_launcher;
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x4C */ Matrix34 m_matrix;
    /* 0x7C */ float m_charge; /* seconds of charge, at most 3 */
    /* 0x80 */ bool
        m_chargeSound; /* set once the charge reached 2.4 (AudioManager::PlaySerif with 0xF) */
    /* 0x81 */ bool m_charging;
    /* 0x84 */ AudioLoopHandle m_sound; /* the charge sound */
};
CHECK_SIZEOF_GC(Weapon::ChaosSpear::ChaosSpear, 0xA0);
CHECK_SIZEOF_PS2(Weapon::ChaosSpear::ChaosSpear, 0xE0);

} // namespace ChaosSpear
} // namespace Weapon

/* Creates a Weapon::ChaosSpear::ChaosSpear for owner (name inferred); Player::Shadow::Super::Impl's
 * constructor (0x8027EFC4) gives it to its player. */
boost::shared_ptr<Weapon::ChaosSpear::ChaosSpear>
CreateChaosSpear(const boost::weak_ptr<CharInfo> &owner);

#endif
