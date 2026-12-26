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
 * base): base class for vacuum weapons. Layout and vtable (USA (GUPE8P) 0x80547AC4) come from its
 * constructor (0x80239F34) and destructor (0x8022683C). Method and member names other than
 * m_vacuumingObjectCount (from the North American Xbox release) are inferred from their bodies and
 * callers. */
class WeaponVacuumBase : public WeaponBase {
  public:
    WeaponVacuumBase(const boost::weak_ptr<CharInfo> &owner, int kind);
    virtual ~WeaponVacuumBase() {}
    virtual void fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void Update(float dt);
    /* Begins vacuuming: sets bit 0 of m_flags, and also sets bit 1 when GetOwner() locks to a
     * CharInfo that is not of CATEGORY_PLAYER (name inferred). */
    virtual void StartVacuum();
    /* Stops vacuuming: clears bits 0 and 1 of m_flags (name inferred). */
    virtual void StopVacuum();
    /* Adds count to m_pendingUsedAmmo, which Update latches into m_usedAmmo (name inferred).
     * VacuumObjectTask calls this on construction with m_impl->field_0x14 for kinds 1 and 2. */
    virtual void OnStartVacuumObject(int count);
    /* Adds count to field_0x54, which Update latches into field_0x50 (name inferred).
     * VacuumObjectTask calls this on destruction with m_impl->field_0x14 for kinds 1 and 2;
     * subclasses override it for completion audio and VacuumEgg fill/reward handling. */
    virtual void OnEndVacuumObject(int count);
    /* When m_heldObject has not expired, launches it by calling Shoot with the model's frame 0 +Z
     * direction scaled by s_shootSpeed (30 m/s) plus *velocity (name inferred; ControlVacuum passes
     * the owner's field_0x18 velocity). */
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
    /* Searches from one metre behind frame 0 along its +Z axis within radius and a cone (60 degree
     * half-angle and KeepCategory(CATEGORY_PLAYER) when bit 1 of m_flags is set, else 30 degree
     * half-angle) for the nearest target with Target::Status::Vacuum, excluding targets matching a
     * live owner's field_0x54 when that team id is not -1. */
    boost::weak_ptr<Target> FindVacuumTarget(float radius);
    /* Adds delta to m_vacuumingObjectCount. VacuumObjectTask passes 1 when it starts keeping an
     * object of kind 1 and -1 when it is destroyed. */
    void AddVacuumingObjectCount(int delta);
    /* Stores object in m_heldObject. VacuumObjectTask passes its object for kind 2 and an empty
     * pointer when it is destroyed. */
    void SetHeldObject(const boost::weak_ptr<VacuumObject> &object);
    /* Sets bit 2 of m_flags when set is true and clears it otherwise (ControlVacuum passes
     * PlayerStatus::UnlimitedBullet). */
    void SetUnlimitedAmmo(bool set);
    /* Return m_usedAmmo (latched by Update) and m_vacuumingObjectCount. */
    int GetUsedAmmo();
    int GetVacuumingObjectCount();
    /* Returns false when m_heldObject has expired, otherwise whether bit 0 of its flags (GetFlags,
     * arrival at the target origin) is set. */
    bool IsHeldObjectArrived();

    /* Bit 0: vacuuming active; bit 1: wide search cone / non-player owner; bit 2: unlimited
     * ammunition. */
    /* 0x38 */ UnkBitFlags_80014E04 m_flags;
    /* The North American Xbox release prints "VacuumingObjectCount is odd", in Japanese, when it
     * gets negative (0x2727B0). */
    /* 0x3C */ int m_vacuumingObjectCount;
    /* 0x40 */ boost::weak_ptr<VacuumObject> m_heldObject;
    /* 0x48 */ int m_usedAmmo;
    /* 0x4C */ int m_pendingUsedAmmo;
    /* Latched from field_0x54 in Update (no reader known); field_0x54 is accumulated by
     * OnEndVacuumObject. */
    /* 0x50 */ int field_0x50;
    /* 0x54 */ int field_0x54;
};
CHECK_SIZEOF(Weapon::WeaponVacuumBase, 0x58);

} // namespace Weapon

#endif
