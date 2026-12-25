#ifndef GAME_SAVECYCLELOADIMPL_H
#define GAME_SAVECYCLELOADIMPL_H

#include "Game/SaveCycleController.h"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace Load {

/* The load that SaveCycle::Load::Phase runs (class, member and method names inferred; constructor
 * USA (GUPE8P) 0x8035AE54). It runs a nested save cycle in MODE_CHECK_MODULE
 * (SaveCycle::CheckModule::Phase), shows messages through SaveMessageManager::PollMessage and
 * RequestMessage and starts the memory-card task's read, delete and format requests
 * (TMemoryCardCtrl::Req_Read, Req_Delete and Req_Format). */
class phaseImpl {
  public:
    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x8035A520) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state and clears field_0x14 (name inferred). The calls of it keep
     * UpdateNestedCycle out of line in Update; the PS2 release (SLUS-21261) expands
     * UpdateNestedCycle there and calls its copy of this member, 0x607550, which only stores the
     * state. It does not clear field_0x14 behind those calls either (0x6071CC, 0x6071DC), and
     * here a member that only stores the state, with field_0x14 cleared behind each call, gives
     * the same code. The copy stores one byte, so the states are an enumeration, whose values
     * have no names yet. */
    void SetState(int state) {
        m_state = state;
        field_0x14 = 0.0f;
    }

    /* Steps the load and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 18 sets g_gameState.optionFlags.canSave
     * and the cycle's success flag (SetCycleSucceeded(true)), and state 19 clears the latter;
     * both end the load. */
    bool Update();
    /* Copies words of the loaded save data's first half (UnkObject_800BB74C) to g_gameState and
     * the options it holds to their setters, passes the name of the BGM that is playing back to
     * the audio manager, then copies the first half to the second. Does not read this. */
    void ApplyLoadedOptions();
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in state 2, which nothing in
     * this file enters; the constructor does not set the three words it reads (portable builds
     * clear them). Requires m_cycle to be non-null. */
    void UpdateNestedCycle();
    /* Moves to state when message id is answered with 2. */
    void PollConfirmMessage(int id, int state);
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void PollChoiceMessage(int id, int state1, int state2, int state3);
    /* The object's part of SaveCycle::Load::Phase::Draw (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for Check::phaseImpl::Draw:
     * the phase calls its scoped_ptr's 8-byte accessor out of line (USA 0x8035A41C calls
     * 0x8035A440) and discards the result. Revisit if the member's original body or name is
     * found. */
    void Draw() {}

    /* 0x00 */ int m_state; /* 0 to 19; the constructor starts at 0 */
    /* 0x04 */ int m_matchState;
    /* 0x08 */ int m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
    /* Cleared with every state change; not read in this file (meaning unknown). */
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(phaseImpl, 0x18);

} // namespace Load
} // namespace SaveCycle

#endif
