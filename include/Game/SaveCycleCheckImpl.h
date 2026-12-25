#ifndef GAME_SAVECYCLECHECKIMPL_H
#define GAME_SAVECYCLECHECKIMPL_H

#include "Game/SaveCycleController.h"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace Check {

/* The memory-card check that SaveCycle::Check::Phase runs (class, member and method names
 * inferred; constructor USA (GUPE8P) 0x8035A408). It shows messages through
 * SaveMessageManager::PollMessage and RequestMessage, starts the memory-card task's format,
 * create, read and delete requests (TMemoryCardCtrl::Req_Format, Req_Create, Req_Read and
 * Req_Delete) and runs a nested save cycle in MODE_CHECK_MODULE (SaveCycle::CheckModule::Phase). */
class phaseImpl {
  public:
    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x80359B1C) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle != 0) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep UpdateNestedCycle out of line in
     * Update; the PS2 release (SLUS-21261) expands UpdateNestedCycle there and calls its copy of
     * this member, 0x6121F0. That copy stores one byte, so the states are an enumeration, whose
     * values have no names yet. */
    void SetState(int state) {
        m_state = state;
    }

    /* Steps the check and returns false when it has finished (name inferred). Without a
     * memory-card task it returns false at once. State 22 sets the cycle's success flag
     * (SetCycleSucceeded(true)) and state 23 clears it; both end the check. USA (GUPE8P) and
     * Japan (GUPJ8P) wait in state 22 until message 0x28 is answered with 2; PAL (GUPP8P) waits
     * for that answer in state 0 instead, before the check starts. */
    bool Update();
    /* Copies words of the save data's first half (UnkObject_800BB74C) to g_gameState and the
     * options it holds to their setters, then copies the first half to the second. Does not read
     * this. */
    void ApplyLoadedOptions();
    /* Moves to state when message id is answered with 2. */
    void PollConfirmMessage(int id, int state);
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in state 3, which nothing in
     * this file enters; the constructor does not set the three words it reads (portable builds
     * clear them). Requires m_cycle to be non-null. */
    void UpdateNestedCycle();
    /* The object's part of SaveCycle::Check::Phase::Draw (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred. The phase calls its scoped_ptr's
     * 8-byte accessor out of line (USA 0x80359A18 calls 0x80359A3C) and discards the result.
     * Measured: calling an empty inline member through operator-> gives that call; the statements
     * m_impl.get(), m_impl.operator->(), *m_impl and m_impl.operator*() are removed. Which of the
     * identical accessors the original called is inferred (operator->). Load::Phase and
     * Save::Phase have the same call (USA 0x8035A41C, 0x8035AE64). Revisit if the member's
     * original body or name is found. */
    void Draw() {}
    /* Moves to state1, state2 or state3 when message id is answered with 1, 2 or 3. */
    void PollChoiceMessage(int id, int state1, int state2, int state3);

    /* 0x00 */ int m_state; /* 0 to 23; the constructor starts at 1 (PAL: 0) */
    /* 0x04 */ int m_matchState;
    /* 0x08 */ int m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
};
CHECK_SIZEOF(phaseImpl, 0x14);

} // namespace Check
} // namespace SaveCycle

#endif
