#ifndef GAME_WEAPONLOCKONMARK_H
#define GAME_WEAPONLOCKONMARK_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Weapon {

class LockonMarkImpl;

/* Weapon::LockonMark (class name from RTTI, with Task as its only base): the task that draws a
 * 2D lock-on reticle over a Target and notifies the target's CharInfo with AnnounceAttackCommand
 * on creation and destruction. */
class LockonMark : public Task {
  public:
    /* Creates a LockonMark task under task-manager layer 15, allocates its LockonMarkImpl for
     * target, and stores this into *ownerSlot when ownerSlot is non-null. */
    LockonMark(LockonMark **ownerSlot, const boost::weak_ptr<Target> &target);
    virtual ~LockonMark();
    /* Advances m_impl by dt and sets Task flag 1 when it finishes (requires non-null m_impl). */
    virtual void Update(float dt);

    /* Sets the target-space offset forwarded to Target::fn_801E73EC (USA (GUPE8P) 0x80061D10;
     * requires non-null m_impl). */
    void fn_80061D10(const Fn8040Vector3 &offset);
    /* Clears m_ownerSlot so the destructor does not write through it (USA (GUPE8P) 0x80061D04). */
    void fn_80061D04();

    /* 0x28 */ boost::scoped_ptr<LockonMarkImpl> m_impl;
    /* 0x2C */ LockonMark **m_ownerSlot;
};
CHECK_SIZEOF(Weapon::LockonMark, 0x30);

} // namespace Weapon

#endif
