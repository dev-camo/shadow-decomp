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

/* Weapon::LockonTarget (class name from the RTTI of its shared_ptr control block): a target that a
 * weapon or an enemy has locked on to, and the mark that shows it on the screen. The names of its
 * functions and members are inferred. */
class LockonTarget {
  public:
    LockonTarget();
    ~LockonTarget();

    /* True while the target exists and bit 0 of its m_flags is set (Target::IsEnabled). */
    bool IsValid();
    /* Passes referencePos on to the mark (LockonMark::SetReferencePosition), or forgets a mark that
     * has finished. */
    void UpdateMarkReference(const Vector3 &referencePos);
    /* The body (USA (GUPE8P) 0x80061050) only returns, so the object's own address is the result: a
     * reference to m_target. The const qualifiers are inferred. */
    const boost::weak_ptr<Target> &GetTarget() const;
    /* The const reference is inferred. */
    void SetTarget(const boost::weak_ptr<Target> &target);
    void ResetTarget();
    /* Create and finish the mark. A mark stores itself in m_mark. */
    void CreateMark();
    void DestroyMark();
    /* Tells the target's character, when there is one, that a homing bullet of attacker comes
     * (AnnounceAttackCommand). */
    void AnnounceAttack(const boost::weak_ptr<CharInfo> &attacker);

    /* 0x0 */ boost::weak_ptr<Target> m_target;
    /* 0x8 */ LockonMark *m_mark;
};
CHECK_SIZEOF(Weapon::LockonTarget, 0xC);

} // namespace Weapon

#endif
