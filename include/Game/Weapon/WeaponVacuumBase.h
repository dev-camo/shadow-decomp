#ifndef GAME_WEAPON_WEAPONVACUUMBASE_H
#define GAME_WEAPON_WEAPONVACUUMBASE_H

#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Weapon/WeaponBase.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class VacuumObject;

namespace Weapon {

/* Weapon::WeaponVacuumBase (class name from RTTI, with Weapon::WeaponBase as its only direct
 * base): base class for vacuum weapons. Layout and vtable (USA (GUPE8P) 0x80547AC4) come from its
 * constructor (0x80239F34) and destructor (0x8022683C). Method and member names other than
 * m_vacuumingObjectCount (from the North American Xbox release) are inferred from their bodies and
 * callers. */
class WeaponVacuumBase : public WeaponBase {
  public:
    /* The bit numbers of m_flags. */
    enum Flag {
        FLAG_VACUUMING = 0,
        FLAG_SEARCH_PLAYERS = 1, /* the owner is not a player: only players are vacuumed */
        FLAG_UNLIMITED_AMMO = 2  /* the objects cost no ammunition */
    };

    WeaponVacuumBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind);
    virtual ~WeaponVacuumBase() {}
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    virtual void Update(float dt);
    /* Start and stop vacuuming. StartVacuum sets FLAG_SEARCH_PLAYERS too when the owner is a
     * character that is not a player. */
    virtual void StartVacuum();
    virtual void StopVacuum();
    /* VacuumObjectTask calls these when an object of VacuumObject::KIND_ABSORB or KIND_HOLD starts
     * to fly to the weapon and when its task ends, with the ammunition that the object costs. They
     * add it to m_pendingUsedAmmo and to m_pendingVacuumedAmmo. VacuumPod and VacuumEgg also play
     * a sound at the end, and VacuumEgg fills up. */
    virtual void OnStartVacuumObject(int ammo);
    virtual void OnEndVacuumObject(int ammo);
    /* When m_heldObject has not expired, launches it by calling Shoot with the model's frame 0 +Z
     * direction scaled by s_shootSpeed (30 m/s) plus *velocity (name inferred; ControlVacuum passes
     * the owner's velocity). */
    virtual void Shoot(const Vector3 *velocity);
    /* Returns the weapon's muzzle transform matrix (frame 0 in VacuumPod and VacuumEgg; name
     * inferred). */
    virtual const Matrix34 *GetMuzzleMatrix() = 0;
    /* Informs the weapon of its ammunition count (name inferred): WeaponVacuumBase ignores it,
     * while VacuumEgg updates its fill progress and model scale. Called by ControlVacuum on
     * construction. */
    virtual void SyncAmmo(int ammo) {}

    /* Non-virtual helpers defined in the WeaponVacuumBase translation unit (names inferred). */
    /* Returns whether m_heldObject has not expired. */
    bool HasHeldObject();
    /* Searches from one metre behind frame 0 along its +Z axis within radius and a cone (with
     * FLAG_SEARCH_PLAYERS a half-angle of 60 degrees and KeepCategory(CATEGORY_PLAYER), else 30
     * degrees) for the nearest target with Target::Status::Vacuum, except those of characters with
     * the m_userID of a live owner, unless that is -1. */
    boost::weak_ptr<Target> FindVacuumTarget(float radius);
    /* Adds delta to m_vacuumingObjectCount. VacuumObjectTask passes 1 when it starts keeping an
     * object of VacuumObject::KIND_ABSORB and -1 when it is destroyed. */
    void AddVacuumingObjectCount(int delta);
    /* Stores object in m_heldObject. VacuumObjectTask passes its object for
     * VacuumObject::KIND_HOLD and an empty pointer when it is destroyed. */
    void SetHeldObject(const boost::weak_ptr<VacuumObject> &object);
    /* Sets or clears FLAG_UNLIMITED_AMMO. ControlVacuum passes PlayerStatus::UnlimitedBullet. */
    void SetUnlimitedAmmo(bool set);
    /* Return m_usedAmmo and m_vacuumingObjectCount. */
    int GetUsedAmmo();
    int GetVacuumingObjectCount();
    /* Returns false when m_heldObject has expired, otherwise whether VacuumObject::FLAG_ARRIVED of
     * its flags (GetFlags, arrival at the target origin) is set. */
    bool IsHeldObjectArrived();

    /* 0x38 */ BitSet32 m_flags;
    /* The North American Xbox release prints "VacuumingObjectCount is odd", in Japanese, when it
     * gets negative (0x2727B0). */
    /* 0x3C */ int m_vacuumingObjectCount;
    /* 0x40 */ boost::weak_ptr<VacuumObject> m_heldObject;
    /* The ammunition for the objects that started to fly to the weapon between the last two
     * updates, and for those since the last one. */
    /* 0x48 */ int m_usedAmmo;
    /* 0x4C */ int m_pendingUsedAmmo;
    /* The same for the objects whose tasks ended. Nothing reads it. */
    /* 0x50 */ int m_vacuumedAmmo;
    /* 0x54 */ int m_pendingVacuumedAmmo;
};
CHECK_SIZEOF_GC(Weapon::WeaponVacuumBase, 0x58);

} // namespace Weapon

#endif
