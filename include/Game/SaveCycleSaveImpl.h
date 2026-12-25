#ifndef GAME_SAVECYCLESAVEIMPL_H
#define GAME_SAVECYCLESAVEIMPL_H

#include "Game/SaveCycleController.h"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace Save {

/* The save that SaveCycle::Save::Phase runs (class, member and method names inferred; constructor
 * USA (GUPE8P) 0x8035B9FC). It first asks about settings that changed since the last save
 * (PollChangedSettings), then runs a nested save cycle in MODE_CHECK_MODULE
 * (SaveCycle::CheckModule::Phase), shows messages through SaveMessageManager::PollMessage and
 * RequestMessage and starts the memory-card task's format, create, delete and write requests
 * (TMemoryCardCtrl::Req_Format, Req_Create, Req_Delete and Req_Write). */
class phaseImpl {
  public:
    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x8035AF68) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep UpdateNestedCycle out of line in
     * Update; the PS2 release (SLUS-21261) expands UpdateNestedCycle there and calls its copy of
     * this member, 0x608570. That copy stores one byte, so the states are an enumeration, whose
     * values have no names yet. */
    void SetState(int state) {
        m_state = state;
    }

    /* Steps the save and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 23 sets g_gameState.optionFlags.canSave
     * and the cycle's success flag (SetCycleSucceeded(true)), and state 24 clears both; both end
     * the save. */
    bool Update();
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in state 3, which nothing in
     * this file enters; the constructor does not set the three words it reads (portable builds
     * clear them). Requires m_cycle to be non-null. */
    void UpdateNestedCycle();
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void PollChoiceMessage(int id, int state1, int state2, int state3);
    /* Compares settings of the save data's first half (UnkObject_800BB74C) with its second half
     * and, for the first that differs, shows its message; when it is answered with 2, marks the
     * setting in the second half. Returns true when a message was shown, false when nothing
     * differs (behaviour from its body; meaning of the settings unknown). Does not read this. */
    bool PollChangedSettings();
    /* The object's part of SaveCycle::Save::Phase::Draw (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for Check::phaseImpl::Draw:
     * the phase calls its scoped_ptr's 8-byte accessor out of line (USA 0x8035AE64 calls
     * 0x8035AE88) and discards the result. Revisit if the member's original body or name is
     * found. */
    void Draw() {}

    /* 0x00 */ int m_state; /* 0 to 24; the constructor starts at 0 */
    /* 0x04 */ int m_matchState;
    /* 0x08 */ int m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
};
CHECK_SIZEOF(phaseImpl, 0x14);

} // namespace Save
} // namespace SaveCycle

#endif
