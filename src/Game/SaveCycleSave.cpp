/* SaveCycle::Save::Phase and the save it runs (classes described in Game/SaveCycle.h and
 * Game/UnkObject_8035B9FC.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/UnkGlobal_8057D6A0.h"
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
        m_state = state1;
        break;
    case 2:
        m_state = state2;
        break;
    case 3:
        m_state = state3;
        break;
    }
}

void UnkObject_8035B9FC::fn_8035B914() {
    m_cycle->fn_802E3E7C();
    if (m_cycle->fn_802E3E34()) {
        if (field_0x10 == fn_802E4774()) {
            m_state = field_0x4;
        } else {
            m_state = field_0x8;
        }
    }
}

bool UnkObject_8035B9FC::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(
        Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    if (card->fn_80298E5C() == 3) {
        switch (m_state) {
        case 0:
        case 22:
        case 23:
        case 24:
            break;
        default:
            m_state = 4;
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
            m_state = 1;
        }
        break;
    case 1:
        m_state = 2;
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
                m_state = 14;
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
                m_state = 16;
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
        if (card->fn_802999CC()) {
            m_state = 7;
            lbl_8057D6A0.field_0x82 = 0;
        }
        break;
    case 7:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x17, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
                if (card->fn_80299A8C()) {
                    m_state = 11;
                }
                break;
            case 5:
            case 6:
                m_state = 9;
                break;
            default:
                m_state = 8;
                break;
            }
        }
        break;
    case 8:
        m_state = 1;
        break;
    case 9:
        fn_8035B978(0xE, 22, 1, 24);
        break;
    case 10:
        if (card->fn_80298E88()) {
            if (card->fn_80299A8C()) {
                m_state = 11;
                lbl_8057D6A0.field_0x82 = 0;
            }
        } else {
            fn_8035B978(0x15, 24, 1, 24);
        }
        break;
    case 11:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
                m_state = 23;
                break;
            case 5:
                m_state = 9;
                break;
            default:
                m_state = 12;
                break;
            }
        }
        break;
    case 12:
        m_state = 1;
        break;
    case 13:
        card->fn_80298E80(false);
        m_state = 14;
        /* fall through */
    case 14:
        if (card->fn_80299AEC()) {
            m_state = 15;
            lbl_8057D6A0.field_0x82 = 0;
        }
        break;
    case 15:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x20, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
                m_state = 23;
                break;
            case 11:
                m_state = 16;
                break;
            case 8:
                m_state = 18;
                break;
            case 5:
                m_state = 9;
                break;
            default:
                m_state = 17;
                break;
            }
            card->fn_80298E80(true);
        }
        break;
    case 16:
        fn_8035B978(0x31, 22, 1, 13);
        break;
    case 17:
        m_state = 1;
        break;
    case 18:
        fn_8035B978(0x27, 22, 1, 19);
        break;
    case 19:
        if (card->fn_8029996C()) {
            lbl_8057D6A0.field_0x82 = 0;
            m_state = 20;
        }
        break;
    case 20:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x33, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
            case 9:
                m_state = 10;
                break;
            default:
                m_state = 21;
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
        lbl_8057D6A0.field_0x7C.field_0x1 = 1;
        fn_802E478C(true);
        return false;
    case 24:
        lbl_8057D6A0.field_0x7C.field_0x1 = 0;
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
        if (current.field_0x16E0.fn_800BBDD8(settings[i].bit1) !=
                saved.field_0x16E0.fn_800BBDD8(settings[i].bit1) ||
            current.field_0x16E0.fn_800BBDD8(settings[i].bit2) !=
                saved.field_0x16E0.fn_800BBDD8(settings[i].bit2)) {
            /* One bit set in the first half selects message[0], both select message[1]. */
            int index = (current.field_0x16E0.fn_800BBDD8(settings[i].bit1) != false) +
                        (current.field_0x16E0.fn_800BBDD8(settings[i].bit2) != false) - 1;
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
                if (current.field_0x16E0.fn_800BBDD8(settings[i].bit1)) {
                    saved.field_0x16E0.fn_801E5828(settings[i].bit1);
                }
                if (current.field_0x16E0.fn_800BBDD8(settings[i].bit2)) {
                    saved.field_0x16E0.fn_801E5828(settings[i].bit2);
                }
            }
            return true;
        }
    }

    if (current.field_0x16E0.fn_800BBDD8(10) != saved.field_0x16E0.fn_800BBDD8(10)) {
        if (fn_802E58B4(
                Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                0x44, 0, 0) == 2) {
            saved.field_0x16E0.fn_801E5828(10);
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
