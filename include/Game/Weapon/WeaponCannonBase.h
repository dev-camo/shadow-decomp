#ifndef GAME_WEAPON_WEAPONCANNONBASE_H
#define GAME_WEAPON_WEAPONCANNONBASE_H

#include "Game/Weapon/WeaponBase.h"
#include "layout_check.h"

struct WeaponModelDesc;

namespace Weapon {
namespace Bullet {
class BulletHit;
} // namespace Bullet

/* Weapon::WeaponCannonBase (class name from RTTI, with Weapon::WeaponBase as its only base): the
 * base class of the cannons. The names are inferred. */
class WeaponCannonBase : public WeaponBase {
  public:
    /* Creates the model from desc. Without desc there is no model; EmbeddedBazooka::Bazooka does
     * that and therefore overrides Shoot and EstimateHit, which use the model without a test. */
    WeaponCannonBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind,
                     const WeaponModelDesc *desc);
    virtual ~WeaponCannonBase();
    /* Also places the model, when there is one. */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* Starts a new count of the fired shots and advances the model, when there is one. */
    virtual void Update(float dt);
    /* Shoots a bullet from the model's frame 0, plays the effects of a shot and returns the seconds
     * until the next one, 0.5. */
    virtual float Shoot();
    /* Returns what such a bullet would hit within 2 seconds (Weapon::Bullet::EstimateHit).
     * ControlCannon shows its aiming effect there. */
    virtual Bullet::BulletHit EstimateHit();
    /* For the sound and the effects of a shot. The Shoot of this class calls it. */
    virtual void PlayShotEffects() = 0;

    /* The number of shots fired since the last Update.
     * Matching workaround: as WeaponGunBase::GetFiredCount. ControlCannon::Update calls operator->
     * before the test (USA (GUPE8P) 0x8023BC28), as the PS2 release does (SLUS-21261, 0x5026F8). */
    int GetFiredCount() const {
        return m_firedCount;
    }

    /* 0x38 */ int m_firedCount;
};
CHECK_SIZEOF_GC(Weapon::WeaponCannonBase, 0x3C);

} // namespace Weapon

#endif
