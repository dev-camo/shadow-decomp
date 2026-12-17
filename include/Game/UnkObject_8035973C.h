#ifndef GAME_UNKOBJECT_8035973C_H
#define GAME_UNKOBJECT_8035973C_H

#include "layout_check.h"
#include <dolphin/types.h>

/* The memory-card check that SaveCycle::CheckModule::Phase runs (placeholder name after its
 * constructor, USA (GUPE8P) 0x8035973C). Member and method names are inferred. */
class UnkObject_8035973C {
  public:
    UnkObject_8035973C();
    /* Matching workaround: the empty user-declared destructor is inferred. With it,
     * boost::checked_delete<UnkObject_8035973C> stays out of line in ~scoped_ptr (USA 0x803596B8,
     * called from 0x8035966C), as in the original; an implicit destructor lets ~scoped_ptr expand
     * checked_delete in place. Revisit if the object's real destructor is found. */
    ~UnkObject_8035973C() {}

    /* Steps the check and returns false when it has finished (name inferred). It probes slot A,
     * then asks the memory-card task to check the card. Each outcome passes a result code
     * (1 to 10) to fn_802E477C and moves to state 5. A card that passes the check ends in state
     * 4, which sets the save cycle's byte (fn_802E478C(true)) and clears the result; state 5
     * clears the byte. Without a memory-card task the check returns false at once. */
    bool Update();

    /* 0x0 */ int m_state;       /* 0 to 5 */
    /* 0x4 */ s32 m_probeResult; /* the CARDProbeEx result for slot A */
};
CHECK_SIZEOF(UnkObject_8035973C, 0x8);

#endif
