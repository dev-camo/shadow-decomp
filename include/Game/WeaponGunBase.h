#ifndef GAME_WEAPONGUNBASE_H
#define GAME_WEAPONGUNBASE_H

#include "Game/WeaponBase.h"
#include "layout_check.h"

namespace Weapon {

/* Weapon::WeaponGunBase (class name from RTTI, with Weapon::WeaponBase as its only base): the base
 * class of the weapons that shoot. The layout comes from its constructor and destructor, which are
 * defined elsewhere with its other functions. Member and method names marked inferred are not
 * original; the virtual functions that have a base implementation keep placeholder names after
 * it. The slots below receive their vectors by address; their const reference spellings are
 * inferred. */
class WeaponGunBase : public WeaponBase {
  public:
    /* Passes owner, arg1 and 1 to WeaponBase's constructor and clears field_0x38. */
    WeaponGunBase(const boost::weak_ptr<CharInfo> &owner, int arg1);
    virtual ~WeaponGunBase();
    /* Clears field_0x38. */
    virtual void Update(float dt);
    /* Pure in this class. Weapon::HeavyShot's implementations fire a bullet from its model's frame
     * 0, the first along the frame's direction, the second towards target, and return 0.125;
     * Weapon::ChaosSpear::ChaosSpear's do nothing and return -1 (names inferred; HeavyShot passes
     * arg on as arg4 of the bullet parameters, whose meaning is unknown). */
    virtual float Shoot(const Vector3 &arg) = 0;
    virtual float ShootAt(const Vector3 &arg, const Vector3 &target) = 0;
    /* The base implementation returns 0 (inline; first kept copy is in
     * Game/WeaponAntiAircraftRifle.cpp at USA (GUPE8P) 0x8005C0CC);
     * Weapon::ChaosSpear::ChaosSpear's fires its charged spear and passes arg on as arg4 of the
     * bullet parameters. */
    virtual float fn_8005C0CC(const Vector3 &arg) {
        return 0.0f;
    }
    /* The base implementations do nothing (inline; first kept copies are in
     * Game/WeaponAntiAircraftRifle.cpp at USA (GUPE8P) 0x8005C0D4 and 0x8005C0D8);
     * Weapon::ChaosSpear::ChaosSpear's start and stop its charge. */
    virtual void fn_8005C0D4() {}
    virtual void fn_8005C0D8() {}

    /* Adds count to field_0x38 (Weapon::HeavyShot passes 1 for each shot). */
    void fn_8005EB94(int count);

    /* Returns field_0x38.
     * Matching workaround: as WeaponCannonBase::GetField0x38, this inline member stands for an
     * unknown original accessor. The Gun control object's Update (USA (GUPE8P) 0x8023C6E8) calls
     * the smart pointer's operator-> out of line (0x8023C7F8) and reads the word in place, while
     * its second read (0x8023C7B4) expands operator-> in place. Revisit when the original accessor
     * is identified. */
    int GetField0x38() const {
        return field_0x38;
    }

    /* 0x38 */ int field_0x38;
};
CHECK_SIZEOF(Weapon::WeaponGunBase, 0x3C);

} // namespace Weapon

#endif
