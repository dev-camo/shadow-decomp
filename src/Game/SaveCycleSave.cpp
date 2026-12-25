/* SaveCycle::Save::Phase and the save it runs (classes described in Game/SaveCycle.h and
 * Game/UnkObject_8035B9FC.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/UnkObject_8035B9FC.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

UnkObject_8035B9FC::UnkObject_8035B9FC() : m_state(0), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* fn_8035B914 reads these words and nothing in this file sets them (state 3, which calls
     * it, is never entered). Portable builds clear them. */
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
#endif
}

void UnkObject_8035B9FC::fn_8035B978(int id, int state1, int state2, int state3) {
    switch (fn_802E58B4(
        Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(), id, 0, 0)) {
    case 1:
        SetState(state1);
        break;
    case 2:
        SetState(state2);
        break;
    case 3:
        SetState(state3);
        break;
    }
}

void UnkObject_8035B9FC::fn_8035B914() {
    m_cycle->fn_802E3E7C();
    if (m_cycle->fn_802E3E34()) {
        if (field_0x10 == fn_802E4774()) {
            SetState(field_0x4);
        } else {
            SetState(field_0x8);
        }
    }
}

bool UnkObject_8035B9FC::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(UnkObject_802E4908::Instance()->m_task);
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
        if (!fn_8035B014()) {
            SetState(1);
        }
        break;
    case 1:
        SetState(2);
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = new UnkObject_802E472C(8);
        break;
    case 2:
        /* m_cycle is used without a null check: state 1 must have allocated it. */
        m_cycle->fn_802E3E7C();
        if (m_cycle->fn_802E3E34()) {
            switch (fn_802E4774()) {
            case 0:
                SetState(14);
                break;
            case 1:
                fn_8035B978(7, 22, 1, 24);
                break;
            case 2:
                fn_8035B978(3, 10, 22, 24);
                break;
            case 3:
                fn_8035B978(0x13, 22, 1, 5);
                break;
            case 4:
                fn_8035B978(0x15, 22, 1, 24);
                break;
            case 5:
                fn_8035B978(0xB, 22, 1, 24);
                break;
            case 6:
                fn_8035B978(0xE, 22, 1, 24);
                break;
            case 7:
                SetState(16);
                break;
            case 8:
                fn_8035B978(0x27, 22, 1, 19);
                break;
            case 9:
                fn_8035B978(0xF, 22, 1, 5);
                break;
            case 10:
            default:
                fn_8035B978(0xE, 22, 1, 24);
                break;
            }
        }
        break;
    case 3:
        fn_8035B914();
        break;
    case 4:
        fn_8035B978(7, 22, 1, 24);
        break;
    case 5:
        fn_8035B978(0x2A, 6, 1, 24);
        break;
    case 6:
        if (card->Req_Format()) {
            SetState(7);
            g_gameState.canReset = false;
        }
        break;
    case 7:
        g_gameState.canReset = false;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x17, 0, 0);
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
        fn_8035B978(0xE, 22, 1, 24);
        break;
    case 10:
        if (card->CheckEnough()) {
            if (card->Req_Create()) {
                SetState(11);
                g_gameState.canReset = false;
            }
        } else {
            fn_8035B978(0x15, 24, 1, 24);
        }
        break;
    case 11:
        g_gameState.canReset = false;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0, 0, 0);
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
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x20, 0, 0);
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
        fn_8035B978(0x31, 22, 1, 13);
        break;
    case 17:
        SetState(1);
        break;
    case 18:
        fn_8035B978(0x27, 22, 1, 19);
        break;
    case 19:
        if (card->Req_Delete()) {
            g_gameState.canReset = false;
            SetState(20);
        }
        break;
    case 20:
        g_gameState.canReset = false;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x33, 0, 0);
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
        fn_8035B978(0x34, 22, 1, 24);
        break;
    case 22:
        fn_8035B978(0x35, 24, 1, 24);
        break;
    case 23:
        g_gameState.optionFlags.canSave = true;
        fn_802E478C(true);
        return false;
    case 24:
        g_gameState.optionFlags.canSave = false;
        fn_802E478C(false);
        return false;
    }

    return true;
}

bool UnkObject_8035B9FC::fn_8035B014() {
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
            if (fn_802E58B4(
                    Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    message, 0, 0) == 2) {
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
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x44, 0, 0) == 2) {
            saved.field_0x16E0.Set(10);
        }
        return true;
    }
    if (current.field_0x1698 != saved.field_0x1698) {
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x18, 0, 0) == 2) {
            saved.field_0x1698 = 1;
        }
        return true;
    }
    if (current.field_0x1699 != saved.field_0x1699) {
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x1A, 0, 0) == 2) {
            saved.field_0x1699 = 1;
        }
        return true;
    }
    return false;
}

namespace SaveCycle {
namespace Save {

Phase::Phase() : CycleBase(2), field_0x8(new UnkObject_8035B9FC) {}

Phase::~Phase() {}

/* Uses field_0x8 without a null check: allocating it in the constructor must have succeeded. */
bool Phase::fn_802E4798() {
    return field_0x8->Update();
}

void Phase::fn_802E4794() {
    field_0x8->fn_802E4794();
}

} // namespace Save
} // namespace SaveCycle
