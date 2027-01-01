#ifndef GAME_SAVECYCLE_SAVECYCLELOADIMPL_H
#define GAME_SAVECYCLE_SAVECYCLELOADIMPL_H

#include "Game/SaveCycle/SaveCycleController.h"
#include "Game/SaveCycle/SaveMessageManager.h"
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
    /* States of the load phase (enum and enumerator names inferred; four-byte enumeration in the
     * GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261), where SetState
     * stores m_state at 0x607554 and Update loads m_matchState and m_mismatchState as bytes at
     * 0x6071C8 and 0x6071C4). */
    enum State {
        STATE_START_CHECK = 0,
        STATE_WAIT_CHECK = 1,
        STATE_WAIT_NESTED_CYCLE = 2,
        STATE_REQ_READ = 3,
        STATE_WAIT_READ = 4,
        STATE_PROMPT_CORRUPT = 5,
        STATE_PROMPT_NO_CARD = 6,
        STATE_PROMPT_DAMAGED = 7,
        STATE_REQ_DELETE = 8,
        STATE_WAIT_DELETE = 9,
        STATE_PROMPT_DELETED = 10,
        STATE_PROMPT_DELETE_FAILED = 11,
        STATE_CONFIRM_FORMAT = 12,
        STATE_REQ_FORMAT = 13,
        STATE_WAIT_FORMAT = 14,
        STATE_PROMPT_FORMATTED = 15,
        STATE_FORMAT_RETRY = 16,
        STATE_PROMPT_FORMAT_FAILED = 17,
        STATE_SUCCEED = 18,
        STATE_FAIL = 19
    };

    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x8035A520) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state and clears field_0x14 (name inferred). The calls of it keep UpdateNestedCycle
     * out of line in Update; the PS2 release (SLUS-21261) expands UpdateNestedCycle there and calls
     * its copy of this member at 0x607550, which only stores the state. It does not clear
     * field_0x14 behind those calls either (0x6071CC, 0x6071DC), and here a member that only stores
     * the state, with field_0x14 cleared behind each call, gives the same code. */
    void SetState(State state) {
        m_state = state;
        field_0x14 = 0.0f;
    }

    /* Steps the load and returns false when it has finished (name inferred). Without a memory-card
     * task it returns false at once. STATE_SUCCEED sets g_gameState.optionFlags.canSave and the
     * cycle's success flag (SetCycleSucceeded(true)), and STATE_FAIL clears the latter; both end
     * the load. */
    bool Update();
    /* Passes the play time and the options of the loaded save data (SYSTEM_DATA), except for the
     * voice language, on to g_gameState and g_textLanguage and the name of the BGM that is playing
     * back to the audio manager, then copies SaveData::m_current to m_announced. Does not read
     * this. */
    void ApplyLoadedOptions();
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in STATE_WAIT_NESTED_CYCLE, which
     * nothing in this file enters; the constructor does not set the three words it reads (portable
     * builds clear them). Requires m_cycle to be non-null. */
    void UpdateNestedCycle();
    /* Moves to state when message id is answered with ANSWER_2. */
    void PollConfirmMessage(SaveMessageId id, State state);
    /* Moves to state1, state2 or state3 when message id is answered with ANSWER_1, ANSWER_2 or
     * ANSWER_3. */
    void PollChoiceMessage(SaveMessageId id, State state1, State state2, State state3);
    /* The object's part of SaveCycle::Load::Phase::Draw (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for Check::phaseImpl::Draw:
     * the phase calls its scoped_ptr's 8-byte accessor out of line (USA 0x8035A41C calls
     * 0x8035A440) and discards the result. Revisit if the member's original body or name is
     * found. */
    void Draw() {}

    /* 0x00 */ State m_state; /* starts at STATE_START_CHECK */
    /* 0x04 */ State m_matchState;
    /* 0x08 */ State m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
    /* Cleared with every state change; not read in this file (meaning unknown). */
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF_GC(phaseImpl, 0x18);

} // namespace Load
} // namespace SaveCycle

#endif
