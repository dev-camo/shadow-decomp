/* SaveCycle::Check::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h and Game/SaveCycleCheckImpl.h). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/SaveCycleCheckImpl.h"
#include "Game/SaveData.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/TGameDefaultParam.h"
#include <dolphin/os.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Check {

phaseImpl::phaseImpl() : m_state(STATE_START_CHECK), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads these three words, and nothing in this file sets them
     * (STATE_WAIT_NESTED_CYCLE, which calls it, is never entered). Portable builds clear them. */
    m_matchState = STATE_AUTOSAVE_NOTICE;
    m_mismatchState = STATE_AUTOSAVE_NOTICE;
    m_expectedResult = 0;
#endif
#if defined(VERSION_GUPP8P)
    /* PAL starts by waiting for message 0x28 (STATE_AUTOSAVE_NOTICE) and does not wait for it in
     * STATE_SUCCEED. */
    m_state = STATE_AUTOSAVE_NOTICE;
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

void phaseImpl::PollConfirmMessage(int id, State state) {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->PollMessage(
            id, 0, 0) == ANSWER_2) {
        SetState(state);
    }
}

bool phaseImpl::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(CardTaskOwner::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
        switch (m_state) {
        case STATE_AUTOSAVE_NOTICE:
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
    case STATE_AUTOSAVE_NOTICE:
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x28, 0, 0) == ANSWER_2) {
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
            case CHECK_ID_MISMATCH:
                SetState(STATE_REQ_READ);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(1, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(3, STATE_REQ_CREATE, STATE_CONFIRM_NO_SAVE, STATE_FAIL);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(6, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_NO_SPACE:
                PollChoiceMessage(8, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(2, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(4, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(0x2F, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_REQ_DELETE);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(5, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(4, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
                break;
            }
        }
        break;
    case STATE_WAIT_NESTED_CYCLE:
        UpdateNestedCycle();
        break;
    case STATE_PROMPT_NO_CARD:
        PollChoiceMessage(1, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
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
                SetState(STATE_REQ_CREATE);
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
        PollChoiceMessage(4, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_REQ_CREATE:
        if (card->Req_Create()) {
            SetState(STATE_WAIT_CREATE);
            g_gameState.canReset = false;
        }
        break;
    case STATE_WAIT_CREATE:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(STATE_PROMPT_CREATED);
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
    case STATE_PROMPT_CREATED:
        PollConfirmMessage(0x30, STATE_SUCCEED);
        break;
    case STATE_CREATE_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_PROMPT_NO_SPACE:
        PollChoiceMessage(8, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_REQ_READ:
        if (card->Req_Read()) {
            SetState(STATE_WAIT_READ);
        }
        break;
    case STATE_WAIT_READ:
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(STATE_SUCCEED);
                ApplyLoadedOptions();
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
                PollChoiceMessage(0x2F, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_REQ_DELETE);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(STATE_PROMPT_DAMAGED);
                break;
            default:
                SetState(STATE_PROMPT_LOAD_FAILED);
                break;
            }
        }
        break;
    case STATE_PROMPT_LOAD_FAILED:
        PollChoiceMessage(0x24, STATE_CONFIRM_NO_SAVE, STATE_START_CHECK, STATE_FAIL);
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
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(STATE_PROMPT_DAMAGED);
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
        PollChoiceMessage(9, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_SUCCEED:
#if defined(VERSION_GUPP8P)
        SetCycleSucceeded(true);
        return false;
#else
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x28, 0, 0) == ANSWER_2) {
            SetCycleSucceeded(true);
            return false;
        }
        break;
#endif
    case STATE_FAIL:
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

void phaseImpl::ApplyLoadedOptions() {
    SaveData *saveData = SaveData::Instance();
    if (saveData != 0) {
        const SYSTEM_DATA &options = saveData->m_current.system;
        g_gameState.clock.playFrameCount = options.playFrameCount;
        g_gameState.languageSettings.language = options.language;
        g_textLanguage = options.language;
        g_gameState.optionFlags.SetRumbleEnabled(options.isRumbleEnabled);
        if (OSGetSoundMode() == OS_SOUND_MODE_STEREO) {
            if (options.soundMode == SOUND_MODE_SURROUND) {
                g_gameState.soundMode.SetMode(SOUND_MODE_SURROUND);
            } else {
                g_gameState.soundMode.SetMode(SOUND_MODE_STEREO);
            }
        } else {
            g_gameState.soundMode.SetMode(SOUND_MODE_MONO);
        }
    }
    /* Outside the null check in the original (USA 0x80359C68); SaveData::Instance constructs the
     * save data on first use and never returns null. */
    SaveData::Instance()->m_announced = saveData->m_current;
}

Phase::Phase() : CycleBase(MODE_CHECK), m_impl(new phaseImpl) {}

Phase::~Phase() {}

/* Uses m_impl without a null check: allocating it in the constructor must have succeeded. */
bool Phase::Update() {
    return m_impl->Update();
}

void Phase::Draw() {
    m_impl->Draw();
}

} // namespace Check
} // namespace SaveCycle
