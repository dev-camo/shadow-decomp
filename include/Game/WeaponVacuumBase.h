#ifndef GAME_WEAPONVACUUMBASE_H
#define GAME_WEAPONVACUUMBASE_H

#include "Game/Target.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/WeaponBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class VacuumObject;

namespace Weapon {

/* Weapon::WeaponVacuumBase (class name from RTTI, with Weapon::WeaponBase as its only direct
 * base): base class for vacuum weapons. Layout and vtable (USA 0x80547AC4) come from its
 * constructor (0x80239F34) and destructor (0x8022683C). */
class WeaponVacuumBase : public WeaponBase {
  public:
    WeaponVacuumBase(const boost::weak_ptr<CharInfo> &owner, int weaponType);
    virtual ~WeaponVacuumBase() {}
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    virtual void fn_80239CEC();
    virtual void fn_80239CAC();
    virtual void fn_80239C9C(int arg);
    virtual void fn_80239C8C(int arg);
    /* When the object at field_0x40 is live, passes it (Shoot) the point s_pullDistance
     * ahead of the model's matrix plus position (behaviour from its body). The overrides pass
     * position on unchanged, so the parameter is inferred from this body alone. */
    virtual void fn_80239A34(const Vector3 *position);
    virtual const Matrix34 *fn_80277620() = 0;
    virtual void fn_80225CA0(int arg) {}

    /* Non-virtual helpers defined in the WeaponVacuumBase translation unit. */
    bool fn_80239E5C();
    boost::weak_ptr<Target> fn_80239604(float radius);
    /* Adds delta to m_vacuumingObjectCount (behaviour from its body). VacuumObjectTask passes 1
     * when it starts keeping an object of kind 1 and -1 when it is destroyed. */
    void fn_80239E94(int delta);
    /* Stores object in field_0x40 (behaviour from its body). VacuumObjectTask passes its object
     * for kind 2 and an empty pointer when it is destroyed. */
    void fn_80239C28(const boost::weak_ptr<VacuumObject> &object);
    /* Sets bit 2 of field_0x38 when set is true and clears it otherwise. */
    void fn_80239D8C(bool set);
    /* Return field_0x48 and m_vacuumingObjectCount. */
    int fn_80239DCC();
    int fn_80239E8C();
    /* Returns false when the object at field_0x40 has expired, otherwise whether bit 0 of its
     * flags (fn_802380B8) is set. */
    bool fn_80239DD4();

    /* 0x38 */ UnkBitFlags_80014E04 field_0x38;
    /* The North American Xbox release prints "VacuumingObjectCount is odd", in Japanese, when it
     * gets negative (0x2727B0). */
    /* 0x3C */ int m_vacuumingObjectCount;
    /* 0x40 */ boost::weak_ptr<VacuumObject> field_0x40;
    /* 0x48 */ int field_0x48;
    /* 0x4C */ int field_0x4C;
    /* 0x50 */ int field_0x50;
    /* 0x54 */ int field_0x54;
};
CHECK_SIZEOF(Weapon::WeaponVacuumBase, 0x58);

} // namespace Weapon

#endif
