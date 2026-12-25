/* SaveCycle::Check::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h and Game/SaveCycleCheckImpl.h). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/SaveCycleCheckImpl.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/TGameDefaultParam.h"
#include <dolphin/os.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Check {

phaseImpl::phaseImpl() : m_state(1), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads these three words, and nothing in this file sets them (state 3, which
     * calls it, is never entered). Portable builds clear them. */
    m_matchState = 0;
    m_mismatchState = 0;
    m_expectedResult = 0;
#endif
#if defined(VERSION_GUPP8P)
    /* PAL starts by waiting for message 0x28 (state 0) and does not wait for it in state 22. */
    m_state = 0;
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

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
        switch (m_state) {
        case 0:
        case 21:
        case 22:
        case 23:
            break;
        default:
            SetState(4);
            break;
        }
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = 0;
    }

    switch (m_state) {
    case 0:
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x28, 0, 0) == ANSWER_2) {
            SetState(1);
        }
        break;
    case 1:
        SetState(2);
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = new CycleController(MODE_CHECK_MODULE);
        break;
    case 2:
        /* m_cycle is used without a null check: state 1 must have allocated it. */
        m_cycle->Update();
        if (m_cycle->IsFinished()) {
            switch (GetCheckResult()) {
            case CHECK_OK:
            case CHECK_ID_MISMATCH:
                SetState(15);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(1, 23, 1, 23);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(3, 10, 21, 23);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(6, 21, 1, 5);
                break;
            case CHECK_NO_SPACE:
                PollChoiceMessage(8, 23, 1, 23);
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(2, 21, 1, 23);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(4, 21, 1, 23);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(0x2F, 21, 1, 18);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(5, 21, 1, 5);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(4, 21, 1, 23);
                break;
            }
        }
        break;
    case 3:
        UpdateNestedCycle();
        break;
    case 4:
        PollChoiceMessage(1, 23, 1, 23);
        break;
    case 5:
        PollChoiceMessage(0x2A, 6, 1, 23);
        break;
    case 6:
        if (card->Req_Format()) {
            SetState(7);
            g_gameState.canReset = false;
        }
        break;
    case 7:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x17, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(10);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
            case TMemoryCardCtrl::RESULT_UNFORMATTED:
                SetState(9);
                break;
            default:
                SetState(8);
                break;
            }
        }
        break;
    case 8:
        SetState(1);
        break;
    case 9:
        PollChoiceMessage(4, 21, 1, 23);
        break;
    case 10:
        if (card->Req_Create()) {
            SetState(11);
            g_gameState.canReset = false;
        }
        break;
    case 11:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(12);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(9);
                break;
            default:
                SetState(13);
                break;
            }
        }
        break;
    case 12:
        PollConfirmMessage(0x30, 22);
        break;
    case 13:
        SetState(1);
        break;
    case 14:
        PollChoiceMessage(8, 23, 1, 23);
        break;
    case 15:
        if (card->Req_Read()) {
            SetState(16);
        }
        break;
    case 16:
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(22);
                ApplyLoadedOptions();
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
                PollChoiceMessage(0x2F, 21, 1, 18);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(9);
                break;
            default:
                SetState(17);
                break;
            }
        }
        break;
    case 17:
        PollChoiceMessage(0x24, 21, 1, 23);
        break;
    case 18:
        if (card->Req_Delete()) {
            g_gameState.canReset = false;
            SetState(19);
        }
        break;
    case 19:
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
                SetState(9);
                break;
            default:
                SetState(20);
                break;
            }
        }
        break;
    case 20:
        PollChoiceMessage(0x34, 21, 1, 23);
        break;
    case 21:
        PollChoiceMessage(9, 23, 1, 23);
        break;
    case 22:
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
    case 23:
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

void phaseImpl::ApplyLoadedOptions() {
    UnkObject_800BB74C *saveData = UnkObject_800BB74C::Instance();
    if (saveData != 0) {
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
    }
    /* Outside the null check in the original (USA 0x80359C68); UnkObject_800BB74C::Instance
     * constructs the save data on first use and never returns null. */
    UnkObject_800BB74C::Instance()->field_0x1F5C = saveData->field_0x0;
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
