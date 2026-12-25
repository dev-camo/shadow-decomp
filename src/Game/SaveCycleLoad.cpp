/* SaveCycle::Load::Phase and the load it runs (classes described in Game/SaveCycle.h and
 * Game/SaveCycleLoadImpl.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycleLoadImpl.h"
#include "Game/AudioManager.h"
#include <dolphin/os.h>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Load {

phaseImpl::phaseImpl() : m_state(0), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads three of these words and nothing in this file sets them (state 2,
     * which calls it, is never entered); field_0x14 is only written. Portable builds clear them. */
    m_matchState = 0;
    m_mismatchState = 0;
    m_expectedResult = 0;
    field_0x14 = 0.0f;
#endif
}

void phaseImpl::PollChoiceMessage(int id, int state1, int state2, int state3) {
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

void phaseImpl::PollConfirmMessage(int id, int state) {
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

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD && m_state != 18 && m_state != 19) {
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = 0;
        SetState(6);
    }

    switch (m_state) {
    case 0:
        SetState(1);
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = new CycleController(MODE_CHECK_MODULE);
        break;
    case 1:
        /* m_cycle is used without a null check: state 0 must have allocated it. */
        m_cycle->Update();
        if (m_cycle->IsFinished()) {
            switch (GetCheckResult()) {
            case CHECK_OK:
                SetState(3);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(0x11, 19, 0, 19);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(0xD, 19, 0, 19);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(0x29, 19, 0, 12);
                break;
            case CHECK_NO_SPACE:
                if (card->Get_Exist() > 0) {
                    SetState(3);
                } else {
                    PollChoiceMessage(0xD, 19, 0, 19);
                }
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(0x10, 19, 0, 19);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(0x12, 19, 0, 19);
                break;
            case CHECK_ID_MISMATCH:
                SetState(3);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(0x14, 19, 0, 8);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(0x32, 19, 0, 12);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(0x12, 19, 0, 19);
                break;
            }
        }
        break;
    case 2:
        UpdateNestedCycle();
        break;
    case 3:
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x22, 0, 0);
        if (card->Req_Read()) {
            SetState(4);
        }
        break;
    case 4:
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x22, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(18);
                ApplyLoadedOptions();
                break;
            case TMemoryCardCtrl::RESULT_NO_CARD:
                SetState(6);
                break;
            case TMemoryCardCtrl::RESULT_ERROR:
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(7);
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
            case TMemoryCardCtrl::RESULT_NO_FILE:
                SetState(5);
                break;
            default:
                SetState(0);
                break;
            }
        }
        break;
    case 5:
        PollChoiceMessage(0x14, 19, 0, 8);
        break;
    case 6:
        PollChoiceMessage(0x11, 19, 0, 19);
        break;
    case 7:
        PollChoiceMessage(0x12, 19, 0, 19);
        break;
    case 8:
        if (card->Req_Delete()) {
            g_gameState.canReset = false;
            SetState(9);
        }
        break;
    case 9:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x33, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
            case TMemoryCardCtrl::RESULT_NO_FILE:
                SetState(10);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(7);
                break;
            default:
                SetState(11);
                break;
            }
        }
        break;
    case 10:
        PollConfirmMessage(0x25, 19);
        break;
    case 11:
        PollConfirmMessage(0x26, 19);
        break;
    case 12:
        PollChoiceMessage(0x2A, 13, 0, 19);
        break;
    case 13:
        if (card->Req_Format()) {
            SetState(14);
            g_gameState.canReset = false;
        }
        break;
    case 14:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x17, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(15);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
            case TMemoryCardCtrl::RESULT_UNFORMATTED:
                SetState(17);
                break;
            default:
                SetState(16);
                break;
            }
        }
        break;
    case 15:
        PollConfirmMessage(0x1E, 19);
        break;
    case 16:
        SetState(0);
        break;
    case 17:
        PollChoiceMessage(0x12, 19, 0, 19);
        break;
    case 18:
        g_gameState.optionFlags.canSave = true;
        SetCycleSucceeded(true);
        return false;
    case 19:
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

void phaseImpl::ApplyLoadedOptions() {
    UnkObject_800BB74C *saveData = UnkObject_800BB74C::Instance();
    if (saveData != 0) {
        char bgmName[0x100];
        const char *playing = AudioManager::Instance()->GetBGMFileName();
#ifndef SHADOW_MATCHING
        /* The original leaves the buffer unset when no BGM is playing and then tests its first
         * byte. Portable builds start it empty. */
        bgmName[0] = '\0';
#endif
        if (playing != 0) {
            std::strcpy(bgmName, playing);
        }

        const UnkRecord_801E51E4 &options = saveData->field_0x0.field_0x18;
        g_gameState.clock.playFrameCount = options.field_0x10;
        g_gameState.languageSettings.language = options.language;
        g_textLanguage = options.language;
        g_gameState.optionFlags.SetRumbleEnabled(options.field_0xC);
        if (OSGetSoundMode() == OS_SOUND_MODE_STEREO) {
            if (options.field_0x8 == 2) {
                g_gameState.soundMode.SetMode(2);
            } else {
                g_gameState.soundMode.SetMode(0);
            }
        } else {
            g_gameState.soundMode.SetMode(1);
        }

        if (bgmName[0] != '\0') {
            AudioManager::Instance()->PlayBGM(bgmName);
        }
    }
    /* Outside the null check in the original (USA 0x8035A6A0); UnkObject_800BB74C::Instance
     * constructs the save data on first use and never returns null. */
    UnkObject_800BB74C::Instance()->field_0x1F5C = saveData->field_0x0;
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
