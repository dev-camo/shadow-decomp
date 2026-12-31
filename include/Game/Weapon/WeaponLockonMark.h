#ifndef GAME_WEAPON_WEAPONLOCKONMARK_H
#define GAME_WEAPON_WEAPONLOCKONMARK_H

#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Weapon {

class LockonMarkImpl;

/* Weapon::LockonMark (class name from RTTI, with Task as its only base): the task that draws the
 * mark of a lock-on over its target. It tells the target's character when the mark appears and when
 * it goes (AnnounceAttackCommand). The names of its functions and members are inferred. */
class LockonMark : public Task {
  public:
    /* The mark stores itself in *ownerSlot, unless that is null, and its destructor clears
     * *ownerSlot. */
    LockonMark(LockonMark **ownerSlot, const boost::weak_ptr<Target> &target);
    virtual ~LockonMark();
    /* Finishes the task once the mark has faded out, or at once when the target goes while the mark
     * still fades in. */
    virtual void Update(float dt);

    /* The mark stands at the point of the target that is nearest to referencePos
     * (Target::GetClosestPoint): a LineTarget is a line, any other target a point. */
    void SetReferencePosition(const Vector3 &referencePos);
    /* After this the destructor leaves *ownerSlot alone. */
    void DetachOwner();

    /* 0x28 */ boost::scoped_ptr<LockonMarkImpl> m_impl;
    /* 0x2C */ LockonMark **m_ownerSlot;
};
CHECK_SIZEOF(Weapon::LockonMark, 0x30);

} // namespace Weapon

#endif
