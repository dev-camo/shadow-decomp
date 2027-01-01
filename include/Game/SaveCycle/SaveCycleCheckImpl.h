#ifndef GAME_SAVECYCLE_SAVECYCLECHECKIMPL_H
#define GAME_SAVECYCLE_SAVECYCLECHECKIMPL_H

#include "Game/SaveCycle/SaveCycleController.h"
#include "Game/SaveCycle/SaveMessageManager.h"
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
    /* States of the startup memory-card check (enum and enumerator names inferred; four-byte
     * enumeration in the GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261),
     * where SetState stores m_state at 0x6121F4 and Update loads m_matchState and m_mismatchState
     * as bytes at 0x611874 and 0x611870). Nothing in this file enters STATE_PROMPT_NO_SPACE:
     * STATE_WAIT_CHECK shows the same message itself. */
    enum State {
        STATE_AUTOSAVE_NOTICE = 0,
        STATE_START_CHECK = 1,
        STATE_WAIT_CHECK = 2,
        STATE_WAIT_NESTED_CYCLE = 3,
        STATE_PROMPT_NO_CARD = 4,
        STATE_CONFIRM_FORMAT = 5,
        STATE_REQ_FORMAT = 6,
        STATE_WAIT_FORMAT = 7,
        STATE_FORMAT_RETRY = 8,
        STATE_PROMPT_DAMAGED = 9,
        STATE_REQ_CREATE = 10,
        STATE_WAIT_CREATE = 11,
        STATE_PROMPT_CREATED = 12,
        STATE_CREATE_RETRY = 13,
        STATE_PROMPT_NO_SPACE = 14,
        STATE_REQ_READ = 15,
        STATE_WAIT_READ = 16,
        STATE_PROMPT_LOAD_FAILED = 17,
        STATE_REQ_DELETE = 18,
        STATE_WAIT_DELETE = 19,
        STATE_PROMPT_DELETE_FAILED = 20,
        STATE_CONFIRM_NO_SAVE = 21,
        STATE_SUCCEED = 22,
        STATE_FAIL = 23
    };

    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x80359B1C) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep UpdateNestedCycle out of line in Update;
     * the PS2 release (SLUS-21261) expands UpdateNestedCycle there and calls its copy of this
     * member at 0x6121F0. */
    void SetState(State state) {
        m_state = state;
    }

    /* Steps the check and returns false when it has finished (name inferred). Without a memory-card
     * task it returns false at once. STATE_SUCCEED sets the cycle's success flag
     * (SetCycleSucceeded(true)) and STATE_FAIL clears it; both end the check. USA (GUPE8P) and
     * Japan (GUPJ8P) wait in STATE_SUCCEED until SAVE_MSG_AUTOSAVE_NOTICE is answered with
     * ANSWER_2; PAL (GUPP8P) waits for that answer in STATE_AUTOSAVE_NOTICE instead, before the
     * check starts. */
    bool Update();
    /* Passes the play time and the options of the save data (SYSTEM_DATA), except for the voice
     * language, on to g_gameState and g_textLanguage, then copies SaveData::m_current to
     * m_announced. Does not read this. */
    void ApplyLoadedOptions();
    /* Moves to state when message id is answered with ANSWER_2. */
    void PollConfirmMessage(SaveMessageId id, State state);
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in STATE_WAIT_NESTED_CYCLE, which
     * nothing in this file enters; the constructor does not set the three words it reads (portable
     * builds clear them). Requires m_cycle to be non-null. */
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
    /* Moves to state1, state2 or state3 when message id is answered with ANSWER_1, ANSWER_2 or
     * ANSWER_3. */
    void PollChoiceMessage(SaveMessageId id, State state1, State state2, State state3);

    /* 0x00 */ State m_state; /* starts at STATE_START_CHECK (PAL: STATE_AUTOSAVE_NOTICE) */
    /* 0x04 */ State m_matchState;
    /* 0x08 */ State m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
};
CHECK_SIZEOF_GC(phaseImpl, 0x14);
CHECK_SIZEOF_PS2(phaseImpl, 0xC);

} // namespace Check
} // namespace SaveCycle

#endif
