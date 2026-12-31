#ifndef GAME_SAVECYCLE_SAVECYCLECHECKMODULEIMPL_H
#define GAME_SAVECYCLE_SAVECYCLECHECKMODULEIMPL_H

#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace CheckModule {

/* The memory-card check that SaveCycle::CheckModule::Phase runs (class, member and method names
 * inferred; constructor USA (GUPE8P) 0x8035973C). */
class phaseImpl {
  public:
    /* States of the memory-card check module (enum and enumerator names inferred; four-byte
     * enumeration in the GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261)
     * at 0x6642D4 and 0x664314). */
    enum State {
        STATE_PROBE = 0,
        STATE_REQ_EXIST = 1,
        STATE_WAIT_EXIST = 2,
        STATE_CHECK_RESULT = 3,
        STATE_SUCCEED = 4,
        STATE_FAIL = 5
    };

    phaseImpl();
    /* Matching workaround: the empty user-declared destructor is inferred. With it,
     * boost::checked_delete<phaseImpl> stays out of line in ~scoped_ptr (USA 0x803596B8, called
     * from 0x8035966C), as in the original; an implicit destructor lets ~scoped_ptr expand
     * checked_delete in place. Revisit if the object's real destructor is found. */
    ~phaseImpl() {}

    /* Steps the check and returns false when it has finished (name inferred). It probes slot A,
     * then asks the memory-card task to check the card. Each failure passes a CheckResult code (1
     * to 10) to SetCheckResult and moves to STATE_FAIL. A card that passes the check ends in
     * STATE_SUCCEED, which sets the cycle's success flag (SetCycleSucceeded(true)) and clears the
     * result; STATE_FAIL clears the flag. Without a memory-card task the check returns false at
     * once. */
    bool Update();

    /* 0x0 */ State m_state;
    /* 0x4 */ s32 m_probeResult; /* the CARDProbeEx result for slot A */
};
CHECK_SIZEOF(phaseImpl, 0x8);

} // namespace CheckModule
} // namespace SaveCycle

#endif
