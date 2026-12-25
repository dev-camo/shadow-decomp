/* SaveCycle::Save::Phase and the save it runs (classes described in Game/SaveCycle.h and
 * Game/SaveCycleSaveImpl.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include "Game/SaveCycleSaveImpl.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace SaveCycle {
namespace Save {

phaseImpl::phaseImpl() : m_state(0), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* UpdateNestedCycle reads these words and nothing in this file sets them (state 3, which calls
     * it, is never entered). Portable builds clear them. */
    m_matchState = 0;
    m_mismatchState = 0;
    m_expectedResult = 0;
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

bool phaseImpl::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(CardTaskOwner::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
        switch (m_state) {
        case 0:
        case 22:
        case 23:
        case 24:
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
        if (!PollChangedSettings()) {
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
                SetState(14);
                break;
            case CHECK_NO_CARD:
                PollChoiceMessage(7, 22, 1, 24);
                break;
            case CHECK_NO_FILE:
                PollChoiceMessage(3, 10, 22, 24);
                break;
            case CHECK_UNFORMATTED:
                PollChoiceMessage(0x13, 22, 1, 5);
                break;
            case CHECK_NO_SPACE:
                PollChoiceMessage(0x15, 22, 1, 24);
                break;
            case CHECK_WRONG_DEVICE:
                PollChoiceMessage(0xB, 22, 1, 24);
                break;
            case CHECK_ERROR:
                PollChoiceMessage(0xE, 22, 1, 24);
                break;
            case CHECK_ID_MISMATCH:
                SetState(16);
                break;
            case CHECK_CORRUPT:
                PollChoiceMessage(0x27, 22, 1, 19);
                break;
            case CHECK_WRONG_ENCODING:
                PollChoiceMessage(0xF, 22, 1, 5);
                break;
            case CHECK_FATAL_ERROR:
            default:
                PollChoiceMessage(0xE, 22, 1, 24);
                break;
            }
        }
        break;
    case 3:
        UpdateNestedCycle();
        break;
    case 4:
        PollChoiceMessage(7, 22, 1, 24);
        break;
    case 5:
        PollChoiceMessage(0x2A, 6, 1, 24);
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
                if (card->Req_Create()) {
                    SetState(11);
                }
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
        PollChoiceMessage(0xE, 22, 1, 24);
        break;
    case 10:
        if (card->CheckEnough()) {
            if (card->Req_Create()) {
                SetState(11);
                g_gameState.canReset = false;
            }
        } else {
            PollChoiceMessage(0x15, 24, 1, 24);
        }
        break;
    case 11:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(23);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(9);
                break;
            default:
                SetState(12);
                break;
            }
        }
        break;
    case 12:
        SetState(1);
        break;
    case 13:
        card->SetCheckID(false);
        SetState(14);
        /* fall through */
    case 14:
        if (card->Req_Write()) {
            SetState(15);
            g_gameState.canReset = false;
        }
        break;
    case 15:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x20, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
                SetState(23);
                break;
            case TMemoryCardCtrl::RESULT_ID_MISMATCH:
                SetState(16);
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
                SetState(18);
                break;
            case TMemoryCardCtrl::RESULT_BROKEN:
                SetState(9);
                break;
            default:
                SetState(17);
                break;
            }
            card->SetCheckID(true);
        }
        break;
    case 16:
        PollChoiceMessage(0x31, 22, 1, 13);
        break;
    case 17:
        SetState(1);
        break;
    case 18:
        PollChoiceMessage(0x27, 22, 1, 19);
        break;
    case 19:
        if (card->Req_Delete()) {
            g_gameState.canReset = false;
            SetState(20);
        }
        break;
    case 20:
        g_gameState.canReset = false;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->RequestMessage(0x33, 0, 0);
        if (card->GetStatus() == 0) {
            switch (card->GetResult()) {
            case TMemoryCardCtrl::RESULT_OK:
            case TMemoryCardCtrl::RESULT_NO_FILE:
                SetState(10);
                break;
            default:
                SetState(21);
                break;
            }
        }
        break;
    case 21:
        PollChoiceMessage(0x34, 22, 1, 24);
        break;
    case 22:
        PollChoiceMessage(0x35, 24, 1, 24);
        break;
    case 23:
        g_gameState.optionFlags.canSave = true;
        SetCycleSucceeded(true);
        return false;
    case 24:
        g_gameState.optionFlags.canSave = false;
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

bool phaseImpl::PollChangedSettings() {
    UnkObject_801E5614 &current = UnkObject_800BB74C::Instance()->field_0x0.field_0x30;
    UnkObject_801E5614 &saved = UnkObject_800BB74C::Instance()->field_0x1F5C.field_0x30;
    struct Setting {
        int bit1;
        int bit2;
        int message[2];
    };
    const Setting settings[5] = {
        {0, 1, {0x3A, 0x3B}}, {2, 3, {0x3C, 0x3D}}, {4, 5, {0x3E, 0x3F}},
        {6, 7, {0x40, 0x41}}, {8, 9, {0x42, 0x43}},
    };

    for (u32 i = 0; i < 5; i++) {
        if (current.field_0x16E0.Test(settings[i].bit1) !=
                saved.field_0x16E0.Test(settings[i].bit1) ||
            current.field_0x16E0.Test(settings[i].bit2) !=
                saved.field_0x16E0.Test(settings[i].bit2)) {
            /* One bit set in the first half selects message[0], both select message[1]. */
            int index = (current.field_0x16E0.Test(settings[i].bit1) != false) +
                        (current.field_0x16E0.Test(settings[i].bit2) != false) - 1;
#ifdef SHADOW_MATCHING
            /* When neither bit is set in the first half (only the second half has them), the
             * original reads message[-1], which is the row's bit2 (USA 0x8035B118). */
            int message = settings[i].message[index];
#else
            /* Portable builds read the same word without indexing outside the array. */
            int message = index < 0 ? settings[i].bit2 : settings[i].message[index];
#endif
            if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                    ->PollMessage(message, 0, 0) == ANSWER_2) {
                if (current.field_0x16E0.Test(settings[i].bit1)) {
                    saved.field_0x16E0.Set(settings[i].bit1);
                }
                if (current.field_0x16E0.Test(settings[i].bit2)) {
                    saved.field_0x16E0.Set(settings[i].bit2);
                }
            }
            return true;
        }
    }

    if (current.field_0x16E0.Test(10) != saved.field_0x16E0.Test(10)) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x44, 0, 0) == ANSWER_2) {
            saved.field_0x16E0.Set(10);
        }
        return true;
    }
    if (current.field_0x1698 != saved.field_0x1698) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x18, 0, 0) == ANSWER_2) {
            saved.field_0x1698 = 1;
        }
        return true;
    }
    if (current.field_0x1699 != saved.field_0x1699) {
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->PollMessage(0x1A, 0, 0) == ANSWER_2) {
            saved.field_0x1699 = 1;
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
