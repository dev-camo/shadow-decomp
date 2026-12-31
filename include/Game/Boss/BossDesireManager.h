#ifndef GAME_BOSS_BOSSDESIREMANAGER_H
#define GAME_BOSS_BOSSDESIREMANAGER_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Desire {

class DesireBase;

/* Boss AI desire manager (class name, nested Impl, namespace placement, and method/member names
 * inferred). The constructor allocates the pimpl state into m_impl, and the destructor deletes it
 * through boost::scoped_ptr. CreateSlots, SetDesire, SetFlag and Update are member functions (all
 * four take `this` in ECX on the North American Xbox release at 0x127150, 0x126EB0, 0x126E80 and
 * 0x126EF0). Preconditions: the state allocation in the constructor must succeed before any method
 * is called, and the slot allocation in CreateSlots must succeed before SetDesire or Update is
 * called (on a failed allocation the count is kept and Update would read a null array). */
class DesireManager {
  public:
    class Impl;

    /* Manager flag bit indices (names inferred; one byte in the PS2 release (SLUS-21261) at
     * 0x6448B4). */
    enum Flag { FLAG_PAUSE_UPDATE = 0, FLAG_PAUSE_SELECT = 1 };

    DesireManager();
    ~DesireManager();

    /* Updates the desires and selects one (behaviour from its body). Every desire whose
     * DesireBase::FLAG_FORCE_UPDATE is set, or whose DesireBase::FLAG_PAUSE_UPDATE and the
     * manager's FLAG_PAUSE_UPDATE are both clear, gets Update(dt). A desire whose value has reached
     * 1 becomes the selection when its DesireBase::FLAG_FORCE_SELECT is set, or when its
     * DesireBase::FLAG_PAUSE_SELECT and the manager's FLAG_PAUSE_SELECT are both clear; a later
     * selection drops the earlier one's value to 0.98. The last selection gets OnSelect. Empty
     * slots are skipped. */
    void Update(float dt);
    /* Sets (value true) or clears the manager's flag: FLAG_PAUSE_UPDATE suspends the updates and
     * FLAG_PAUSE_SELECT the selection of desires that do not override it. flag must be in
     * [0, 32). */
    void SetFlag(Flag flag, bool value);
    /* Stores desire in slot index. The index is not checked: the slot is at 8 bytes per index from
     * the array, so index must be in [0, count) for the count given to CreateSlots. */
    void SetDesire(int index, const boost::shared_ptr<DesireBase> &desire);
    /* Replaces the slot array with count empty slots (count must not be negative), destroying the
     * previous slots and releasing their desires. It stores count before the allocation and does
     * not check it, so the allocation must succeed (see the class comment). */
    void CreateSlots(int count);

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(DesireManager, 0x4);

} // namespace Desire
} // namespace Boss

#endif
