/* SaveCycle::Load::Phase and the load it runs (classes described in SaveCycle.h and
 * SaveCycleLoadImpl.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle/SaveCycle.h"
#include "Game/System/Singleton.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/SaveCycle/TMemoryCardCtrl.h"
#include "Game/GameState/GameState.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Common/SaveData.h"
#include "Game/SaveCycle/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycle/SaveCycleLoadImpl.h"
#include "Game/Sound/AudioManager.h"
#include <dolphin/os.h>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Load {

phaseImpl::phaseImpl() : m_state(STATE_START_CHECK), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads three of these words and nothing in this file sets them
     * (STATE_WAIT_NESTED_CYCLE, which calls it, is never entered); field_0x14 is only written.
     * Portable builds clear them. */
    m_matchState = STATE_START_CHECK;
    m_mismatchState = STATE_START_CHECK;
    m_expectedResult = 0;
    field_0x14 = 0.0f;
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

void phaseImpl::PollConfirmMessage(SaveMessageId id, State state) {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->PollMessage(
            id, 0, 0) == ANSWER_2) {
        SetState(state);
    }
}

bool phaseImpl::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(CardTaskOwner::Instance()->m_task);
    if (!card) {
        return false;
    }

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD && m_state != STATE_SUCCEED &&
        m_state != STATE_FAIL) {
        if (m_cycle) {
            delete m_cycle;
        }
        m_cycle = 0;
        SetState(STATE_PROMPT_NO_CARD);
    }

    switch (m_state) {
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
                SetState(STATE_REQ_READ);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(SAVE_MSG_LOAD_NO_CARD, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(SAVE_MSG_LOAD_NO_DATA, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(SAVE_MSG_LOAD_UNFORMATTED, STATE_FAIL, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_NO_SPACE:
                if (card->Get_Exist() > 0) {
                    SetState(STATE_REQ_READ);
                } else {
                    PollChoiceMessage(SAVE_MSG_LOAD_NO_DATA, STATE_FAIL, STATE_START_CHECK,
                                      STATE_FAIL);
                }
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(SAVE_MSG_LOAD_WRONG_DEVICE, STATE_FAIL, STATE_START_CHECK,
                                  STATE_FAIL);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(SAVE_MSG_LOAD_DAMAGED, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            case CHECK_ID_MISMATCH:
                SetState(STATE_REQ_READ);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(SAVE_MSG_LOAD_DATA_CORRUPT, STATE_FAIL, STATE_START_CHECK,
                                  STATE_REQ_DELETE);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(SAVE_MSG_LOAD_WRONG_ENCODING, STATE_FAIL, STATE_START_CHECK,
                                  STATE_CONFIRM_FORMAT);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(SAVE_MSG_LOAD_DAMAGED, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
                break;
            }
        }
        break;
    case STATE_WAIT_NESTED_CYCLE:
        UpdateNestedCycle();
        break;
    case STATE_REQ_READ:
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(SAVE_MSG_LOADING, 0, 0);
        if (card->Req_Read()) {
            SetState(STATE_WAIT_READ);
        }
        break;
    case STATE_WAIT_READ:
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(SAVE_MSG_LOADING, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(STATE_SUCCEED);
                ApplyLoadedOptions();
                break;
            case TMemoryCardCtrl::RESULT_NO_CARD:
                SetState(STATE_PROMPT_NO_CARD);
                break;
            case TMemoryCardCtrl::RESULT_ERROR:
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(STATE_PROMPT_DAMAGED);
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
            case TMemoryCardCtrl::RESULT_NO_FILE:
                SetState(STATE_PROMPT_CORRUPT);
                break;
            default:
                SetState(STATE_START_CHECK);
                break;
            }
        }
        break;
    case STATE_PROMPT_CORRUPT:
        PollChoiceMessage(SAVE_MSG_LOAD_DATA_CORRUPT, STATE_FAIL, STATE_START_CHECK,
                          STATE_REQ_DELETE);
        break;
    case STATE_PROMPT_NO_CARD:
        PollChoiceMessage(SAVE_MSG_LOAD_NO_CARD, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_PROMPT_DAMAGED:
        PollChoiceMessage(SAVE_MSG_LOAD_DAMAGED, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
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
                SetState(STATE_PROMPT_DELETED);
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
    case STATE_PROMPT_DELETED:
        PollConfirmMessage(SAVE_MSG_DATA_DELETED, STATE_FAIL);
        break;
    case STATE_PROMPT_DELETE_FAILED:
        PollConfirmMessage(SAVE_MSG_DELETE_FAILED, STATE_FAIL);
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
                SetState(STATE_PROMPT_FORMATTED);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
            case TMemoryCardCtrl::RESULT_UNFORMATTED:
                SetState(STATE_PROMPT_FORMAT_FAILED);
                break;
            default:
                SetState(STATE_FORMAT_RETRY);
                break;
            }
        }
        break;
    case STATE_PROMPT_FORMATTED:
        PollConfirmMessage(SAVE_MSG_FORMAT_SUCCESS, STATE_FAIL);
        break;
    case STATE_FORMAT_RETRY:
        SetState(STATE_START_CHECK);
        break;
    case STATE_PROMPT_FORMAT_FAILED:
        PollChoiceMessage(SAVE_MSG_LOAD_DAMAGED, STATE_FAIL, STATE_START_CHECK, STATE_FAIL);
        break;
    case STATE_SUCCEED:
        g_gameState.optionFlags.canSave = true;
        SetCycleSucceeded(true);
        return false;
    case STATE_FAIL:
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

void phaseImpl::ApplyLoadedOptions() {
    SaveData *saveData = SaveData::Instance();
    if (saveData) {
        char bgmName[0x100];
        const char *playing = AudioManager::Instance()->GetBGMFileName();
#ifndef SHADOW_MATCHING
        /* The original leaves the buffer unset when no BGM is playing and then tests its first
         * byte. Portable builds start it empty. */
        bgmName[0] = '\0';
#endif
        if (playing) {
            std::strcpy(bgmName, playing);
        }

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

        if (bgmName[0] != '\0') {
            AudioManager::Instance()->PlayBGM(bgmName);
        }
    }
    /* Outside the null check in the original (USA 0x8035A6A0); SaveData::Instance constructs the
     * save data on first use and never returns null. */
    SaveData::Instance()->m_announced = saveData->m_current;
}

Phase::Phase() : CycleBase(MODE_LOAD), m_impl(new phaseImpl) {}

Phase::~Phase() {}

/* Uses m_impl without a null check: allocating it in the constructor must have succeeded. */
bool Phase::Update() {
    return m_impl->Update();
}

void Phase::Draw() {
    m_impl->Draw();
}

} // namespace Load
} // namespace SaveCycle
