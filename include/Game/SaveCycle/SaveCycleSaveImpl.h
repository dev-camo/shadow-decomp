#ifndef GAME_SAVECYCLE_SAVECYCLESAVEIMPL_H
#define GAME_SAVECYCLE_SAVECYCLESAVEIMPL_H

#include "Game/SaveCycle/SaveCycleController.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {
namespace Save {

/* The save that SaveCycle::Save::Phase runs (class, member and method names inferred; constructor
 * USA (GUPE8P) 0x8035B9FC). It first shows what was unlocked since the last save
 * (PollUnlockNotices), then runs a nested save cycle in MODE_CHECK_MODULE
 * (SaveCycle::CheckModule::Phase), shows messages through SaveMessageManager::PollMessage and
 * RequestMessage and starts the memory-card task's format, create, delete and write requests
 * (TMemoryCardCtrl::Req_Format, Req_Create, Req_Delete and Req_Write). */
class phaseImpl {
  public:
    /* States of the save phase (enum and enumerator names inferred; four-byte enumeration in the
     * GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261), where SetState
     * stores m_state at 0x608574 and Update loads m_matchState and m_mismatchState as bytes at
     * 0x607CE8 and 0x607CE4). */
    enum State {
        STATE_CHECK_UNLOCKS = 0,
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
        STATE_CREATE_RETRY = 12,
        STATE_FORCE_WRITE = 13,
        STATE_REQ_WRITE = 14,
        STATE_WAIT_WRITE = 15,
        STATE_PROMPT_OVERWRITE = 16,
        STATE_WRITE_RETRY = 17,
        STATE_PROMPT_CORRUPT = 18,
        STATE_REQ_DELETE = 19,
        STATE_WAIT_DELETE = 20,
        STATE_PROMPT_DELETE_FAILED = 21,
        STATE_CONFIRM_NO_SAVE = 22,
        STATE_SUCCEED = 23,
        STATE_FAIL = 24
    };

    phaseImpl();
    /* Destroys the nested cycle. Declared in the class: the original keeps
     * checked_delete<phaseImpl> out of line (USA 0x8035AF68) and expands this body there. */
    ~phaseImpl() {
        if (m_cycle) {
            delete m_cycle;
            m_cycle = 0;
        }
    }

    /* Enters a state (name inferred). The calls of it keep UpdateNestedCycle out of line in Update;
     * the PS2 release (SLUS-21261) expands UpdateNestedCycle there and calls its copy of this
     * member at 0x608570. */
    void SetState(State state) {
        m_state = state;
    }

    /* Steps the save and returns false when it has finished (name inferred). Without a memory-card
     * task it returns false at once. STATE_SUCCEED sets g_gameState.optionFlags.canSave and the
     * cycle's success flag (SetCycleSucceeded(true)), and STATE_FAIL clears both; both end the
     * save. */
    bool Update();
    /* Steps the nested cycle; when it has ended, moves to m_matchState if GetCheckResult returned
     * m_expectedResult, otherwise to m_mismatchState. Called only in STATE_WAIT_NESTED_CYCLE, which
     * nothing in this file enters; the constructor does not set the three words it reads (portable
     * builds clear them). Requires m_cycle to be non-null. */
    void UpdateNestedCycle();
    /* Moves to state1, state2 or state3 when message id is answered with ANSWER_1, ANSWER_2 or
     * ANSWER_3. */
    void PollChoiceMessage(SaveMessageId id, State state1, State state2, State state3);
    /* Compares the unlock flags of SaveData::m_current with those of m_announced and, for the first
     * that differs, shows its unlock notice (five two-level special weapons in
     * SAVE_MSG_UNLOCK_SAMURAI_BLADE..SAVE_MSG_UNLOCK_HEAL_CANNON_LV2: Samurai Blade, Satellite
     * Laser, Vacuum Egg, Omochao Gun and Heal Cannon; Shadow Rifle in SAVE_MSG_UNLOCK_SHADOW_RIFLE;
     * Last Story in SAVE_MSG_UNLOCK_LAST_STORY; Expert Mode in SAVE_MSG_UNLOCK_EXPERT_MODE); when
     * it is answered with ANSWER_2, marks the unlock in m_announced. Returns true when a notice was
     * shown, false when nothing differs. Does not read this. */
    bool PollUnlockNotices();
    /* The object's part of SaveCycle::Save::Phase::Draw (name inferred from that caller).
     * Matching workaround: the empty inline member is inferred, as for Check::phaseImpl::Draw:
     * the phase calls its scoped_ptr's 8-byte accessor out of line (USA 0x8035AE64 calls
     * 0x8035AE88) and discards the result. Revisit if the member's original body or name is
     * found. */
    void Draw() {}

    /* 0x00 */ State m_state; /* starts at STATE_CHECK_UNLOCKS */
    /* 0x04 */ State m_matchState;
    /* 0x08 */ State m_mismatchState;
    /* 0x0C */ CycleController *m_cycle; /* the nested cycle (MODE_CHECK_MODULE), or null */
    /* 0x10 */ u32 m_expectedResult;
};
CHECK_SIZEOF_GC(phaseImpl, 0x14);
CHECK_SIZEOF_PS2(phaseImpl, 0xC);

} // namespace Save
} // namespace SaveCycle

#endif
