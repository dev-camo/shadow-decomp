#ifndef GAME_UNKDESIREMANAGER_80337510_H
#define GAME_UNKDESIREMANAGER_80337510_H

#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Desire {
class DesireBase;
} // namespace Desire
} // namespace Boss

/* The 0xC-byte state that a desire manager owns (placeholder name; its destructor is at USA
 * (GUPE8P) 0x80337558). Game/fn_803370C8.cpp defines it: the slot count, the manager's flags
 * and the slot array. */
class UnkDesireManagerState_80337558;

/* Boss AI desire manager (placeholder name; original class name unknown). Its constructor
 * (0x80337510) allocates the state into m_state, and its destructor (0x80337454) destroys it
 * through 0x803374A0 and 0x803374EC, which deletes the state (flag 1): the scoped_ptr ownership
 * chain. fn_8033735C allocates the slot array through m_state, fn_80337328 registers a desire
 * into that array by index, fn_80337300 sets a flag bit, and fn_803370C8 updates the desires
 * (behaviour inferred from callers). Preconditions: the state allocation in the constructor must
 * succeed before any of these functions is called, and the slot allocation in fn_8033735C must
 * succeed before fn_80337328 or fn_803370C8 is called (on a failed allocation the count is kept
 * and the update would read a null array). */
class UnkDesireManager_80337510 {
  public:
    UnkDesireManager_80337510();
    ~UnkDesireManager_80337510();

    /* 0x0 */ boost::scoped_ptr<UnkDesireManagerState_80337558> m_state;
};
CHECK_SIZEOF(UnkDesireManager_80337510, 0x4);

extern "C" {
/* Updates the desires and selects one (behaviour from its body). Every desire whose flag 2 is set,
 * or whose flag 0 and the state's flag 0 are both clear, gets Update(dt). A desire whose value has
 * reached 1 becomes the selection when its flag 3 is set, or when its flag 1 and the state's flag
 * 1 are both clear; a later selection drops the earlier one's value to 0.98. The last selection
 * gets OnSelect. Empty slots are skipped. */
void fn_803370C8(UnkDesireManager_80337510 *manager, float dt);
/* Sets (value true) or clears the state's flag flagIndex: 0 suspends the updates and 1 the
 * selection of desires that do not override it. flagIndex must be in [0, 32). */
void fn_80337300(UnkDesireManager_80337510 *manager, int flagIndex, bool value);
/* Stores desire in slot desireIndex. The index is not checked: the slot is at 8 bytes per index
 * from the array (0x80337334-0x80337348), so desireIndex must be in [0, count) for the count given
 * to fn_8033735C. */
void fn_80337328(UnkDesireManager_80337510 *manager, int desireIndex,
                 const boost::shared_ptr<Boss::Desire::DesireBase> &desire);
/* Replaces the slot array with count empty slots (count must not be negative), destroying the
 * previous slots and releasing their desires. It stores count before the allocation and does not
 * check it, so the allocation must succeed (see the class comment). */
void fn_8033735C(UnkDesireManager_80337510 *manager, int count);
}

#endif
