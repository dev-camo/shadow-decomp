/* SaveCycle::Load::Phase and the load it runs (classes described in Game/SaveCycle.h and
 * Game/UnkObject_8035AE54.h). File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/UnkObject_8035AE54.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80305AD8.h"
#include <dolphin/os.h>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

UnkObject_8035AE54::UnkObject_8035AE54() : m_state(0), m_cycle(0) {
#ifndef SHADOW_MATCHING
    /* fn_8035AD44 reads three of these words and nothing in this file sets them (state 2, which
     * calls it, is never entered); field_0x14 is only written. Portable builds clear them. */
    field_0x4 = 0;
    field_0x8 = 0;
    field_0x10 = 0;
    field_0x14 = 0.0f;
#endif
}

void UnkObject_8035AE54::fn_8035ADB8(int id, int state1, int state2, int state3) {
    switch (fn_802E58B4(
        Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(), id, 0, 0)) {
    case 1:
        m_state = state1;
        field_0x14 = 0.0f;
        break;
    case 2:
        m_state = state2;
        field_0x14 = 0.0f;
        break;
    case 3:
        m_state = state3;
        field_0x14 = 0.0f;
        break;
    }
}

void UnkObject_8035AE54::fn_8035AD44() {
    m_cycle->fn_802E3E7C();
    if (m_cycle->fn_802E3E34()) {
        if (field_0x10 == fn_802E4774()) {
            m_state = field_0x4;
            field_0x14 = 0.0f;
        } else {
            m_state = field_0x8;
            field_0x14 = 0.0f;
        }
    }
}

void UnkObject_8035AE54::fn_8035ACEC(int id, int state) {
    if (fn_802E58B4(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    id, 0, 0) == 2) {
        m_state = state;
        field_0x14 = 0.0f;
    }
}

bool UnkObject_8035AE54::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(
        Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    if (card->fn_80298E5C() == 3 && m_state != 18 && m_state != 19) {
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = 0;
        m_state = 6;
        field_0x14 = 0.0f;
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        field_0x14 = 0.0f;
        if (m_cycle != 0) {
            delete m_cycle;
        }
        m_cycle = new UnkObject_802E472C(8);
        break;
    case 1:
        /* m_cycle is used without a null check: state 0 must have allocated it. */
        m_cycle->fn_802E3E7C();
        if (m_cycle->fn_802E3E34()) {
            switch (fn_802E4774()) {
            case 0:
                m_state = 3;
                field_0x14 = 0.0f;
                break;
            case 1:
                fn_8035ADB8(0x11, 19, 0, 19);
                break;
            case 2:
                fn_8035ADB8(0xD, 19, 0, 19);
                break;
            case 3:
                fn_8035ADB8(0x29, 19, 0, 12);
                break;
            case 4:
                if (card->fn_80299950() > 0) {
                    m_state = 3;
                    field_0x14 = 0.0f;
                } else {
                    fn_8035ADB8(0xD, 19, 0, 19);
                }
                break;
            case 5:
                fn_8035ADB8(0x10, 19, 0, 19);
                break;
            case 6:
                fn_8035ADB8(0x12, 19, 0, 19);
                break;
            case 7:
                m_state = 3;
                field_0x14 = 0.0f;
                break;
            case 8:
                fn_8035ADB8(0x14, 19, 0, 8);
                break;
            case 9:
                fn_8035ADB8(0x32, 19, 0, 12);
                break;
            case 10:
            default:
                fn_8035ADB8(0x12, 19, 0, 19);
                break;
            }
        }
        break;
    case 2:
        fn_8035AD44();
        break;
    case 3:
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x22, 0, 0);
        if (card->fn_80299B4C()) {
            m_state = 4;
            field_0x14 = 0.0f;
        }
        break;
    case 4:
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x22, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
                m_state = 18;
                field_0x14 = 0.0f;
                fn_8035A5CC();
                break;
            case 3:
                m_state = 6;
                field_0x14 = 0.0f;
                break;
            case 2:
            case 5:
                m_state = 7;
                field_0x14 = 0.0f;
                break;
            case 8:
            case 9:
                m_state = 5;
                field_0x14 = 0.0f;
                break;
            default:
                m_state = 0;
                field_0x14 = 0.0f;
                break;
            }
        }
        break;
    case 5:
        fn_8035ADB8(0x14, 19, 0, 8);
        break;
    case 6:
        fn_8035ADB8(0x11, 19, 0, 19);
        break;
    case 7:
        fn_8035ADB8(0x12, 19, 0, 19);
        break;
    case 8:
        if (card->fn_8029996C()) {
            lbl_8057D6A0.field_0x82 = 0;
            m_state = 9;
            field_0x14 = 0.0f;
        }
        break;
    case 9:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x33, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
            case 9:
                m_state = 10;
                field_0x14 = 0.0f;
                break;
            case 5:
                m_state = 7;
                field_0x14 = 0.0f;
                break;
            default:
                m_state = 11;
                field_0x14 = 0.0f;
                break;
            }
        }
        break;
    case 10:
        fn_8035ACEC(0x25, 19);
        break;
    case 11:
        fn_8035ACEC(0x26, 19);
        break;
    case 12:
        fn_8035ADB8(0x2A, 13, 0, 19);
        break;
    case 13:
        if (card->fn_802999CC()) {
            m_state = 14;
            field_0x14 = 0.0f;
            lbl_8057D6A0.field_0x82 = 0;
        }
        break;
    case 14:
        lbl_8057D6A0.field_0x82 = 0;
        fn_802E585C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                    0x17, 0, 0);
        if (card->fn_80298EBC() == 0) {
            switch (card->fn_80298EB4()) {
            case 0:
                m_state = 15;
                field_0x14 = 0.0f;
                break;
            case 5:
            case 6:
                m_state = 17;
                field_0x14 = 0.0f;
                break;
            default:
                m_state = 16;
                field_0x14 = 0.0f;
                break;
            }
        }
        break;
    case 15:
        fn_8035ACEC(0x1E, 19);
        break;
    case 16:
        m_state = 0;
        field_0x14 = 0.0f;
        break;
    case 17:
        fn_8035ADB8(0x12, 19, 0, 19);
        break;
    case 18:
        lbl_8057D6A0.field_0x7C.field_0x1 = 1;
        fn_802E478C(true);
        return false;
    case 19:
        fn_802E478C(false);
        return false;
    }

    return true;
}

void UnkObject_8035AE54::fn_8035A5CC() {
    UnkObject_800BB74C *saveData = UnkObject_800BB74C::Instance();
    if (saveData != 0) {
        char bgmName[0x100];
        const char *playing = fn_801D51CC(UnkSoundManagerSingleton_80053164::Instance());
#ifndef SHADOW_MATCHING
        /* The original leaves the buffer unset when no BGM is playing and then tests its first
         * byte. Portable builds start it empty. */
        bgmName[0] = '\0';
#endif
        if (playing != 0) {
            std::strcpy(bgmName, playing);
        }

        const UnkRecord_801E51E4 &options = saveData->field_0x0.field_0x18;
        lbl_8057D6A0.field_0x88.field_0x4 = options.field_0x10;
        lbl_8057D6A0.field_0x58.field_0x0 = options.field_0x0;
        lbl_805EE180 = options.field_0x0;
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

        if (bgmName[0] != '\0') {
            fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), bgmName);
        }
    }
    /* Outside the null check in the original (USA 0x8035A6A0); UnkObject_800BB74C::Instance
     * constructs the save data on first use and never returns null. */
    UnkObject_800BB74C::Instance()->field_0x1F5C = saveData->field_0x0;
}

namespace SaveCycle {
namespace Load {

Phase::Phase() : CycleBase(1), field_0x8(new UnkObject_8035AE54) {}

Phase::~Phase() {}

/* Uses field_0x8 without a null check: allocating it in the constructor must have succeeded. */
bool Phase::fn_802E4798() {
    return field_0x8->Update();
}

void Phase::fn_802E4794() {
    field_0x8->fn_802E4794();
}

} // namespace Load
} // namespace SaveCycle
