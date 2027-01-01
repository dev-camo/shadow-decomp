#ifndef GAME_WEAPON_WEAPONGUNBASE_H
#define GAME_WEAPON_WEAPONGUNBASE_H

#include "Game/Weapon/WeaponBase.h"
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponGunBase (class name from RTTI, with Weapon::WeaponBase as its only base): the base
 * class of the guns, of the laser weapons (WeaponLaserBase) and of the chaos spear. The names are
 * inferred, and so are the const references that the functions take. */
class WeaponGunBase : public WeaponBase {
  public:
    WeaponGunBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind);
    virtual ~WeaponGunBase();
    /* Starts a new count of the fired shots. */
    virtual void Update(float dt);
    /* Shoot a bullet straight ahead or towards target. shooterVelocity makes it faster
     * (BulletParam::m_shooterVelocity). They return the seconds until the next shot, or -1 when the
     * trigger has to be released and pressed again for it.
     * They have one name because the North American Xbox release has them the other way round in
     * the tables of all 17 weapons with these functions (Weapon::HandGun: 0x266B90, then 0x266B00):
     * Microsoft's compiler reverses the order of overloaded virtual functions. */
    virtual float Shoot(const Vector3 &shooterVelocity) = 0;
    virtual float Shoot(const Vector3 &shooterVelocity, const Vector3 &target) = 0;
    /* Shoots what has been charged, once the trigger is released, and returns the seconds until the
     * next shot. Only the chaos spear charges; the base returns 0. The first kept copies of the
     * base's three functions are in WeaponAntiAircraftRifle.cpp (USA (GUPE8P) 0x8005C0CC,
     * 0x8005C0D4 and 0x8005C0D8). */
    virtual float ShootCharged(const Vector3 &shooterVelocity) {
        return 0.0f;
    }
    /* Start and stop the charge; the base does nothing. */
    virtual void StartCharge() {}
    virtual void StopCharge() {}

    /* Counts count more fired shots. */
    void AddFiredCount(int count);

    /* The number of shots fired since the last Update.
     * Matching workaround: no copy of this accessor is known. ControlGun::Update tests the number
     * through its shared_ptr, whose operator-> stays a call there (USA (GUPE8P) 0x8023C6EC), as it
     * does in the PS2 release (SLUS-21261, 0x5031B0); a plain read of the member expands it in
     * place. WeaponLockonBase::GetFiredCount, the same function of the lock-on weapons, has a copy
     * (0x8005F9A0). Revisit when a copy of this one is found. */
    int GetFiredCount() const {
        return m_firedCount;
    }

    /* 0x38 */ int m_firedCount;
};
CHECK_SIZEOF_GC(Weapon::WeaponGunBase, 0x3C);

} // namespace Weapon

#endif
