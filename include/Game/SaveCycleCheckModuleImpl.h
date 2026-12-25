#ifndef GAME_SAVECYCLECHECKMODULEIMPL_H
#define GAME_SAVECYCLECHECKMODULEIMPL_H

#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace CheckModule {

/* The memory-card check that SaveCycle::CheckModule::Phase runs (class, member and method names
 * inferred; constructor USA (GUPE8P) 0x8035973C). */
class phaseImpl {
  public:
    phaseImpl();
    /* Matching workaround: the empty user-declared destructor is inferred. With it,
     * boost::checked_delete<phaseImpl> stays out of line in ~scoped_ptr (USA 0x803596B8, called
     * from 0x8035966C), as in the original; an implicit destructor lets ~scoped_ptr expand
     * checked_delete in place. Revisit if the object's real destructor is found. */
    ~phaseImpl() {}

    /* Steps the check and returns false when it has finished (name inferred). It probes slot A,
     * then asks the memory-card task to check the card. Each failure passes a CheckResult code (1
     * to 10) to SetCheckResult and moves to state 5. A card that passes the check ends in state 4,
     * which sets the cycle's success flag (SetCycleSucceeded(true)) and clears the result; state
     * 5 clears the flag. Without a memory-card task the check returns false at once. */
    bool Update();

    /* 0x0 */ int m_state;       /* 0 to 5 */
    /* 0x4 */ s32 m_probeResult; /* the CARDProbeEx result for slot A */
};
CHECK_SIZEOF(phaseImpl, 0x8);

} // namespace CheckModule
} // namespace SaveCycle

#endif
