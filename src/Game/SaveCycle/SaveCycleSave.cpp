/* SaveCycle::Save::Phase and the save it runs (classes described in SaveCycle.h and
 * SaveCycleSaveImpl.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle/SaveCycle.h"
#include "Game/System/Singleton.h"
#include "Game/SaveCycle/TMemoryCardCtrl.h"
#include "Game/GameState/GameState.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Common/SaveData.h"
#include "Game/SaveCycle/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycle/SaveCycleSaveImpl.h"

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

void phaseImpl::PollChoiceMessage(SaveMessageId id, State state1, State state2, State state3) {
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
    if (!card) {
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
        if (m_cycle) {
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
        if (m_cycle) {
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
                PollChoiceMessage(SAVE_MSG_SAVE_NO_CARD, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_FAIL);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(SAVE_MSG_CREATE_DATA, STATE_REQ_CREATE, STATE_CONFIRM_NO_SAVE,
                                  STATE_FAIL);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(SAVE_MSG_SAVE_UNFORMATTED, STATE_CONFIRM_NO_SAVE,
                                  STATE_START_CHECK, STATE_CONFIRM_FORMAT);
                break;
            case CHECK_NO_SPACE:
                PollChoiceMessage(SAVE_MSG_SAVE_NO_SPACE, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_FAIL);
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(SAVE_MSG_SAVE_WRONG_DEVICE, STATE_CONFIRM_NO_SAVE,
                                  STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(SAVE_MSG_SAVE_DAMAGED, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_FAIL);
                break;
            case CHECK_ID_MISMATCH:
                SetState(STATE_PROMPT_OVERWRITE);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(SAVE_MSG_SAVE_DATA_CORRUPT, STATE_CONFIRM_NO_SAVE,
                                  STATE_START_CHECK, STATE_REQ_DELETE);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(SAVE_MSG_SAVE_WRONG_ENCODING, STATE_CONFIRM_NO_SAVE,
                                  STATE_START_CHECK, STATE_CONFIRM_FORMAT);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(SAVE_MSG_SAVE_DAMAGED, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_FAIL);
                break;
            }
        }
        break;
    case STATE_WAIT_NESTED_CYCLE:
        UpdateNestedCycle();
        break;
    case STATE_PROMPT_NO_CARD:
        PollChoiceMessage(SAVE_MSG_SAVE_NO_CARD, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                          STATE_FAIL);
        break;
    case STATE_CONFIRM_FORMAT:
        PollChoiceMessage(SAVE_MSG_CONFIRM_FORMAT, STATE_REQ_FORMAT, STATE_START_CHECK, STATE_FAIL);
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
            ->RequestMessage(SAVE_MSG_FORMATTING, 0, 0);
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
        PollChoiceMessage(SAVE_MSG_SAVE_DAMAGED, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                          STATE_FAIL);
        break;
    case STATE_REQ_CREATE:
        if (card->CheckEnough()) {
            if (card->Req_Create()) {
                SetState(STATE_WAIT_CREATE);
                g_gameState.canReset = false;
            }
        } else {
            PollChoiceMessage(SAVE_MSG_SAVE_NO_SPACE, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        }
        break;
    case STATE_WAIT_CREATE:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(SAVE_MSG_SAVING, 0, 0);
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
            ->RequestMessage(SAVE_MSG_AUTOSAVING, 0, 0);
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
        PollChoiceMessage(SAVE_MSG_SAVE_OVERWRITE, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                          STATE_FORCE_WRITE);
        break;
    case STATE_WRITE_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_PROMPT_CORRUPT:
        PollChoiceMessage(SAVE_MSG_SAVE_DATA_CORRUPT, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                          STATE_REQ_DELETE);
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
            ->RequestMessage(SAVE_MSG_DELETING, 0, 0);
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
        PollChoiceMessage(SAVE_MSG_DELETE_FAILED_RETRY, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                          STATE_FAIL);
        break;
    case STATE_CONFIRM_NO_SAVE:
        PollChoiceMessage(SAVE_MSG_SAVE_CONFIRM_NO_SAVE, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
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
        SaveMessageId message[2];
    };
    const WeaponUnlock weapons[5] = {
        {0, 1, {SAVE_MSG_UNLOCK_SAMURAI_BLADE, SAVE_MSG_UNLOCK_SAMURAI_BLADE_LV2}},
        {2, 3, {SAVE_MSG_UNLOCK_SATELLITE_LASER, SAVE_MSG_UNLOCK_SATELLITE_LASER_LV2}},
        {4, 5, {SAVE_MSG_UNLOCK_VACUUM_EGG, SAVE_MSG_UNLOCK_VACUUM_EGG_LV2}},
        {6, 7, {SAVE_MSG_UNLOCK_OMOCHAO_GUN, SAVE_MSG_UNLOCK_OMOCHAO_GUN_LV2}},
        {8, 9, {SAVE_MSG_UNLOCK_HEAL_CANNON, SAVE_MSG_UNLOCK_HEAL_CANNON_LV2}},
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
            SaveMessageId message = weapons[i].message[index];
#else
            /* Portable builds read the same word without indexing outside the array. */
            SaveMessageId message = index < 0 ? static_cast<SaveMessageId>(weapons[i].level2Bit)
                                              : weapons[i].message[index];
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
                ->PollMessage(SAVE_MSG_UNLOCK_SHADOW_RIFLE, 0, 0) == ANSWER_2) {
            announced.reachedEndings.Set(SaveData::ENDING_LAST_STORY);
        }
        return true;
    }
    if (current.isLastStoryUnlocked != announced.isLastStoryUnlocked) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(SAVE_MSG_UNLOCK_LAST_STORY, 0, 0) == ANSWER_2) {
            announced.isLastStoryUnlocked = true;
        }
        return true;
    }
    if (current.isHardModeUnlocked != announced.isHardModeUnlocked) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(SAVE_MSG_UNLOCK_EXPERT_MODE, 0, 0) == ANSWER_2) {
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
