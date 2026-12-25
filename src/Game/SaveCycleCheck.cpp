/* SaveCycle::Check::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h and Game/UnkObject_8035A408.h). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_8035A408.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/TGameDefaultParam.h"
#include "Game/fn_80305AD8.h"
#include <dolphin/os.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

UnkObject_8035A408::UnkObject_8035A408() : m_state(1), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* fn_8035A320 reads these three words, and nothing in this file sets them (state 3, which
     * calls it, is never entered). Portable builds clear them. */
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
#endif
#if defined(VERSION_GUPP8P)
    /* PAL starts by waiting for message 0x28 (state 0) and does not wait for it in state 22. */
    m_state = 0;
#endif
}

void UnkObject_8035A408::fn_8035A384(int id, int state1, int state2, int state3) {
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

void UnkObject_8035A408::fn_8035A320() {
    m_cycle->fn_802E3E7C();
    if (m_cycle->fn_802E3E34()) {
        if (field_0x10 == fn_802E4774()) {
            SetState(field_0x4);
        } else {
            SetState(field_0x8);
        }
    }
}

void UnkObject_8035A408::fn_8035A2D0(int id, int state) {
    if (fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    id, 0, 0) == 2) {
        SetState(state);
    }
}

bool UnkObject_8035A408::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(UnkObject_802E4908::Instance()->m_task);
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
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x28, 0, 0) == 2) {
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
            case 7:
                SetState(15);
                break;
            case 1:
                fn_8035A384(1, 23, 1, 23);
                break;
            case 2:
                fn_8035A384(3, 10, 21, 23);
                break;
            case 3:
                fn_8035A384(6, 21, 1, 5);
                break;
            case 4:
                fn_8035A384(8, 23, 1, 23);
                break;
            case 5:
                fn_8035A384(2, 21, 1, 23);
                break;
            case 6:
                fn_8035A384(4, 21, 1, 23);
                break;
            case 8:
                fn_8035A384(0x2F, 21, 1, 18);
                break;
            case 9:
                fn_8035A384(5, 21, 1, 5);
                break;
            case 10:
            default:
                fn_8035A384(4, 21, 1, 23);
                break;
            }
        }
        break;
    case 3:
        fn_8035A320();
        break;
    case 4:
        fn_8035A384(1, 23, 1, 23);
        break;
    case 5:
        fn_8035A384(0x2A, 6, 1, 23);
        break;
    case 6:
        if (card->Req_Format()) {
            SetState(7);
            lbl_8057D6A0.field_0x82 = 0;
        }
        break;
    case 7:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x17, 0, 0);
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
        fn_8035A384(4, 21, 1, 23);
        break;
    case 10:
        if (card->Req_Create()) {
            SetState(11);
            lbl_8057D6A0.field_0x82 = 0;
        }
        break;
    case 11:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0, 0, 0);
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
        fn_8035A2D0(0x30, 22);
        break;
    case 13:
        SetState(1);
        break;
    case 14:
        fn_8035A384(8, 23, 1, 23);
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
                fn_80359BC8();
                break;
            case TMemoryCardCtrl::RESULT_CORRUPT:
                fn_8035A384(0x2F, 21, 1, 18);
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
        fn_8035A384(0x24, 21, 1, 23);
        break;
    case 18:
        if (card->Req_Delete()) {
            lbl_8057D6A0.field_0x82 = 0;
            SetState(19);
        }
        break;
    case 19:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x33, 0, 0);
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
        fn_8035A384(0x34, 21, 1, 23);
        break;
    case 21:
        fn_8035A384(9, 23, 1, 23);
        break;
    case 22:
#if defined(VERSION_GUPP8P)
        fn_802E478C(true);
        return false;
#else
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x28, 0, 0) == 2) {
            fn_802E478C(true);
            return false;
        }
        break;
#endif
    case 23:
        fn_802E478C(false);
        return false;
    }

    return true;
}

void UnkObject_8035A408::fn_80359BC8() {
    UnkObject_800BB74C *saveData = UnkObject_800BB74C::Instance();
    if (saveData != 0) {
        const UnkRecord_801E51E4 &options = saveData->field_0x0.field_0x18;
        lbl_8057D6A0.field_0x88.field_0x4 = options.field_0x10;
        lbl_8057D6A0.field_0x58.language = options.language;
        lbl_805EE180 = options.language;
        fn_80305AF0(&lbl_8057D6A0.field_0x7C, options.field_0xC);
        if (OSGetSoundMode() == OS_SOUND_MODE_STEREO) {
            if (options.field_0x8 == 2) {
                fn_80305B88(&lbl_8057D6A0.field_0x78, 2);
            } else {
                fn_80305B88(&lbl_8057D6A0.field_0x78, 0);
            }
        } else {
            fn_80305B88(&lbl_8057D6A0.field_0x78, 1);
        }
    }
    /* Outside the null check in the original (USA 0x80359C68); UnkObject_800BB74C::Instance
     * constructs the save data on first use and never returns null. */
    UnkObject_800BB74C::Instance()->field_0x1F5C = saveData->field_0x0;
}

namespace SaveCycle {
namespace Check {

Phase::Phase() : CycleBase(3), field_0x8(new UnkObject_8035A408) {}

Phase::~Phase() {}

/* Uses field_0x8 without a null check: allocating it in the constructor must have succeeded. */
bool Phase::fn_802E4798() {
    return field_0x8->Update();
}

void Phase::fn_802E4794() {
    field_0x8->fn_802E4794();
}

} // namespace Check
} // namespace SaveCycle
