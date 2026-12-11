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
 * (GUPE8P) 0x80337558, and its layout is not recovered here). */
class UnkDesireManagerState_80337558;

/* Boss AI desire manager (placeholder name; original class name unknown). Its constructor
 * (0x80337510) allocates the state into m_state, and its destructor (0x80337454) destroys it
 * through 0x803374A0 and 0x803374EC, which deletes the state (flag 1): the scoped_ptr ownership
 * chain. fn_8033735C allocates the slot array through m_state, fn_80337328 registers a desire
 * into that array by index, fn_80337300 sets a flag bit, and fn_803370C8 updates the desires
 * (behaviour inferred from callers). Preconditions: the state allocation in the constructor must
 * succeed before calling fn_8033735C, and the slot allocation in fn_8033735C must succeed before
 * calling fn_80337328. */
class UnkDesireManager_80337510 {
  public:
    UnkDesireManager_80337510();
    ~UnkDesireManager_80337510();

    /* 0x0 */ boost::scoped_ptr<UnkDesireManagerState_80337558> m_state;
};
CHECK_SIZEOF(UnkDesireManager_80337510, 0x4);

extern "C" {
/* Scans every slot. A slot's desire gets its virtual Update (vtable 0xC) with dt only when its
 * flag 2 is set, or when neither its flag 0 nor the state's flag 0 is set (0x80337118-0x80337170);
 * the rest of the scan runs for the desire whether or not Update was called. */
void fn_803370C8(UnkDesireManager_80337510 *manager, float dt);
void fn_80337300(UnkDesireManager_80337510 *manager, int flagIndex, bool value);
/* Stores desire in slot desireIndex. The index is not checked: the slot is at 8 bytes per index
 * from the array (0x80337334-0x80337348), so desireIndex must be in [0, count) for the count given
 * to fn_8033735C. */
void fn_80337328(UnkDesireManager_80337510 *manager, int desireIndex,
                 const boost::shared_ptr<Boss::Desire::DesireBase> &desire);
void fn_8033735C(UnkDesireManager_80337510 *manager, int count);
}

#endif
