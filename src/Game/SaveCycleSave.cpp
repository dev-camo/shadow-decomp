/* SaveCycle::Save::Phase and the save it runs (classes described in Game/SaveCycle.h and
 * Game/SaveCycleSaveImpl.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/SaveData.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycleSaveImpl.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Save {

phaseImpl::phaseImpl() : m_state(STATE_CHECK_UNLOCKS), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads these words and nothing in this file sets them
     * (STATE_WAIT_NESTED_CYCLE, which calls it, is never entered). Portable builds clear them. */
    m_matchState = STATE_CHECK_UNLOCKS;
    m_mismatchState = STATE_CHECK_UNLOCKS;
    m_expectedResult = 0;
#endif
}

void phaseImpl::PollChoiceMessage(int id, State state1, State state2, State state3) {
    switch (
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->PollMessage(
            id, 0, 0)) {
    case ANSWER_1:
        SetState(state1);
        break;
    case ANSWER_2:
        SetState(state2);
        break;
    case ANSWER_3:
        SetState(state3);
        break;
    }
}

void phaseImpl::UpdateNestedCycle() {
    m_cycle->Update();
    if (m_cycle->IsFinished()) {
        if (m_expectedResult == GetCheckResult()) {
            SetState(m_matchState);
        } else {
            SetState(m_mismatchState);
        }
    }
}

bool phaseImpl::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(CardTaskOwner::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
        switch (m_state) {
        case STATE_CHECK_UNLOCKS:
        case STATE_CONFIRM_NO_SAVE:
        case STATE_SUCCEED:
        case STATE_FAIL:
            break;
        default:
            SetState(STATE_PROMPT_NO_CARD);
            break;
        }
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = 0;
    }

    switch (m_state) {
    case STATE_CHECK_UNLOCKS:
        if (!PollUnlockNotices()) {
            SetState(STATE_START_CHECK);
        }
        break;
    case STATE_START_CHECK:
        SetState(STATE_WAIT_CHECK);
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = new CycleController(MODE_CHECK_MODULE);
        break;
    case STATE_WAIT_CHECK:
        /* m_cycle is used without a null check: STATE_START_CHECK must have allocated it. */
        m_cycle->Update();
        if (m_cycle->IsFinished()) {
            switch (GetCheckResult()) {
            case CHECK_OK:
                SetState(STATE_REQ_WRITE);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(7, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(3, STATE_REQ_CREATE, STATE_CONFIRM_NO_SAVE, STATE_FAIL);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(0x13, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_NO_SPACE:
                PollChoiceMessage(0x15, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(0xB, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(0xE, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_ID_MISMATCH:
                SetState(STATE_PROMPT_OVERWRITE);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(0x27, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_REQ_DELETE);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(0xF, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(0xE, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            }
        }
        break;
    case STATE_WAIT_NESTED_CYCLE:
        UpdateNestedCycle();
        break;
    case STATE_PROMPT_NO_CARD:
        PollChoiceMessage(7, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_CONFIRM_FORMAT:
        PollChoiceMessage(0x2A, STATE_REQ_FORMAT, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_REQ_FORMAT:
        if (card->Req_Format()) {
            SetState(STATE_WAIT_FORMAT);
            g_gameState.canReset = false;
        }
        break;
    case STATE_WAIT_FORMAT:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x17, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                if (card->Req_Create()) {
                    SetState(STATE_WAIT_CREATE);
                }
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
            case TMemoryCardCtrl::RESULT_UNFORMATTED:
                SetState(STATE_PROMPT_DAMAGED);
                break;
            default:
                SetState(STATE_FORMAT_RETRY);
                break;
            }
        }
        break;
    case STATE_FORMAT_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_PROMPT_DAMAGED:
        PollChoiceMessage(0xE, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_REQ_CREATE:
        if (card->CheckEnough()) {
            if (card->Req_Create()) {
                SetState(STATE_WAIT_CREATE);
                g_gameState.canReset = false;
            }
        } else {
            PollChoiceMessage(0x15, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        }
        break;
    case STATE_WAIT_CREATE:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(STATE_SUCCEED);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(STATE_PROMPT_DAMAGED);
                break;
            default:
                SetState(STATE_CREATE_RETRY);
                break;
            }
        }
        break;
    case STATE_CREATE_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_FORCE_WRITE:
        card->SetCheckID(false);
        SetState(STATE_REQ_WRITE);
        /* fall through */
    case STATE_REQ_WRITE:
        if (card->Req_Write()) {
            SetState(STATE_WAIT_WRITE);
            g_gameState.canReset = false;
        }
        break;
    case STATE_WAIT_WRITE:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x20, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(STATE_SUCCEED);
                break;
            case TMemoryCardCtrl::RESULT_ID_MISMATCH:
                SetState(STATE_PROMPT_OVERWRITE);
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
                SetState(STATE_PROMPT_CORRUPT);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(STATE_PROMPT_DAMAGED);
                break;
            default:
                SetState(STATE_WRITE_RETRY);
                break;
            }
            card->SetCheckID(true);
        }
        break;
    case STATE_PROMPT_OVERWRITE:
        PollChoiceMessage(0x31, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FORCE_WRITE);
        break;
    case STATE_WRITE_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_PROMPT_CORRUPT:
        PollChoiceMessage(0x27, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_REQ_DELETE);
        break;
    case STATE_REQ_DELETE:
        if (card->Req_Delete()) {
            g_gameState.canReset = false;
            SetState(STATE_WAIT_DELETE);
        }
        break;
    case STATE_WAIT_DELETE:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x33, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
            case TMemoryCardCtrl::RESULT_NO_FILE:
                SetState(STATE_REQ_CREATE);
                break;
            default:
                SetState(STATE_PROMPT_DELETE_FAILED);
                break;
            }
        }
        break;
    case STATE_PROMPT_DELETE_FAILED:
        PollChoiceMessage(0x34, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_CONFIRM_NO_SAVE:
        PollChoiceMessage(0x35, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_SUCCEED:
        g_gameState.optionFlags.canSave = true;
        SetCycleSucceeded(true);
        return false;
    case STATE_FAIL:
        g_gameState.optionFlags.canSave = false;
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

bool phaseImpl::PollUnlockNotices() {
    GAME_DATA &current = SaveData::Instance()->m_current.game;
    GAME_DATA &announced = SaveData::Instance()->m_announced.game;
    struct WeaponUnlock {
        int level1Bit;
        int level2Bit;
        int message[2];
    };
    const WeaponUnlock weapons[5] = {
        {0, 1, {0x3A, 0x3B}}, {2, 3, {0x3C, 0x3D}}, {4, 5, {0x3E, 0x3F}},
        {6, 7, {0x40, 0x41}}, {8, 9, {0x42, 0x43}},
    };

    for (u32 i = 0; i < 5; i++) {
        if (current.reachedEndings.Test(weapons[i].level1Bit) !=
                announced.reachedEndings.Test(weapons[i].level1Bit) ||
            current.reachedEndings.Test(weapons[i].level2Bit) !=
                announced.reachedEndings.Test(weapons[i].level2Bit)) {
            /* One bit set in the current data selects message[0], both select message[1]. */
            int index = (current.reachedEndings.Test(weapons[i].level1Bit) != false) +
                        (current.reachedEndings.Test(weapons[i].level2Bit) != false) - 1;
#ifdef SHADOW_MATCHING
            /* When neither bit is set in the current data (only the announced data has them), the
             * original reads message[-1], which is the row's level2Bit (USA 0x8035B118). */
            int message = weapons[i].message[index];
#else
            /* Portable builds read the same word without indexing outside the array. */
            int message = index < 0 ? weapons[i].level2Bit : weapons[i].message[index];
#endif
            if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                    ->PollMessage(message, 0, 0) == ANSWER_2) {
                if (current.reachedEndings.Test(weapons[i].level1Bit)) {
                    announced.reachedEndings.Set(weapons[i].level1Bit);
                }
                if (current.reachedEndings.Test(weapons[i].level2Bit)) {
                    announced.reachedEndings.Set(weapons[i].level2Bit);
                }
            }
            return true;
        }
    }

    if (current.reachedEndings.Test(SaveData::ENDING_LAST_STORY) !=
        announced.reachedEndings.Test(SaveData::ENDING_LAST_STORY)) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x44, 0, 0) == ANSWER_2) {
            announced.reachedEndings.Set(SaveData::ENDING_LAST_STORY);
        }
        return true;
    }
    if (current.isLastStoryUnlocked != announced.isLastStoryUnlocked) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x18, 0, 0) == ANSWER_2) {
            announced.isLastStoryUnlocked = true;
        }
        return true;
    }
    if (current.isHardModeUnlocked != announced.isHardModeUnlocked) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x1A, 0, 0) == ANSWER_2) {
            announced.isHardModeUnlocked = true;
        }
        return true;
    }
    return false;
}

Phase::Phase() : CycleBase(MODE_SAVE), m_impl(new phaseImpl) {}

Phase::~Phase() {}

/* Uses m_impl without a null check: allocating it in the constructor must have succeeded. */
bool Phase::Update() {
    return m_impl->Update();
}

void Phase::Draw() {
    m_impl->Draw();
}

} // namespace Save
} // namespace SaveCycle
