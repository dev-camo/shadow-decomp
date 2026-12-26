#ifndef GAME_LOCKONTARGET_H
#define GAME_LOCKONTARGET_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
struct Vector3;
class Target;

namespace Weapon {

/* Weapon::LockonMark (class name from RTTI): the task that marks the target; defined in
 * Game/WeaponLockonMark.cpp. */
class LockonMark;

/* Weapon::LockonTarget (class name from the RTTI of its shared_ptr control block). Method names
 * are inferred from the implementations and callers. */
class LockonTarget {
  public:
    LockonTarget();
    ~LockonTarget();

    /* True when field_0x0 is live and bit 0 of its Target's m_flags is set (via fn_801E7094). */
    bool IsValid();
    /* Forwards referencePos to LockonMark::SetReferencePosition when live, or clears field_0x8 if
     * gone. */
    void UpdateMarkReference(const Vector3 &referencePos);
    /* Returns field_0x0: the body at USA (GUPE8P) 0x80061050 only returns, leaving the object's
     * address as the result, and BulletSatelliteLaser::SatelliteLaser's constructor locks that
     * result as a weak pointer to a Target. The const qualifiers are inferred. */
    const boost::weak_ptr<Target> &GetTarget() const;
    /* Assigns object to field_0x0 (behaviour inferred from its body; the const reference is
     * inferred, as the bytes do not distinguish it from a pointer). */
    void SetTarget(const boost::weak_ptr<Target> &object);
    /* Releases field_0x0 (calls boost::weak_ptr<Target>::reset). */
    void ResetTarget();
    /* Creates the Weapon::LockonMark task, which stores itself in field_0x8 (behaviour
     * inferred). */
    void CreateMark();
    /* Detaches and finishes the LockonMark task in field_0x8 when non-null, then clears it. */
    void DestroyMark();
    /* Sends an AnnounceAttackCommand(attacker, 3, 4) to the target's CharInfo when the target and
     * its character info are live (behaviour inferred from its body). */
    void AnnounceAttack(const boost::weak_ptr<CharInfo> &attacker);

    /* 0x0 */ boost::weak_ptr<Target> field_0x0;
    /* The mark that CreateMark creates stores itself here; the constructor clears it. */
    /* 0x8 */ LockonMark *field_0x8;
};
CHECK_SIZEOF(Weapon::LockonTarget, 0xC);

} // namespace Weapon

#endif
