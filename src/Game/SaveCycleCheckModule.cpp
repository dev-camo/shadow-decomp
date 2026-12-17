/* SaveCycle::CheckModule::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/Singleton.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/UnkObject_8035973C.h"
#include "Game/UnkObject_802E4908.h"
#include <dolphin/card.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

bool UnkObject_8035973C::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(
        Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance()->m_task);
    if (card == 0) {
        return false;
    }

    switch (m_state) {
    case 0:
        m_probeResult = CARDProbeEx(0, 0, 0);
        m_state = 1;
        // fall through
    case 1:
        switch (m_probeResult) {
        case CARD_RESULT_READY:
            if (card->fn_80299A2C()) {
                m_state = 2;
            }
            break;
        case CARD_RESULT_NOCARD:
            m_state = 5;
            fn_802E477C(1);
            break;
        case CARD_RESULT_WRONGDEVICE:
            m_state = 5;
            fn_802E477C(5);
            break;
        case CARD_RESULT_FATAL_ERROR:
        default:
            m_state = 5;
            fn_802E477C(10);
            break;
        }
        break;
    case 2:
        if (card->fn_80298EBC() != 0) {
            break;
        }
        if (card->fn_80298E5C() == 3) {
            m_state = 5;
            fn_802E477C(1);
            break;
        }
        m_state = 3;
        // fall through
    case 3:
        switch (card->fn_80298EB4()) {
        case 3:
            m_state = 5;
            fn_802E477C(1);
            break;
        case 4:
            m_state = 5;
            fn_802E477C(5);
            break;
        default:
            m_state = 5;
            fn_802E477C(6);
            break;
        case 6:
            m_state = 5;
            fn_802E477C(3);
            break;
        case 11:
            m_state = 5;
            fn_802E477C(7);
            break;
        case 8:
            m_state = 5;
            fn_802E477C(8);
            break;
        case 7:
            m_state = 5;
            fn_802E477C(4);
            break;
        case 9:
            m_state = 5;
            if (card->fn_80298E88()) {
                fn_802E477C(2);
            } else {
                fn_802E477C(4);
            }
            break;
        case 0:
        case 10:
            if (card->fn_80299950() > 0) {
                m_state = 4;
            } else {
                m_state = 5;
                if (card->fn_80298E88()) {
                    fn_802E477C(2);
                } else {
                    fn_802E477C(4);
                }
            }
            break;
        case 12:
            m_state = 5;
            fn_802E477C(9);
            break;
        }
        break;
    case 4:
        fn_802E478C(true);
        fn_802E477C(0);
        return false;
    case 5:
        fn_802E478C(false);
        return false;
    }

    return true;
}

UnkObject_8035973C::UnkObject_8035973C() : m_state(0), m_probeResult(0) {}

namespace SaveCycle {
namespace CheckModule {

Phase::Phase() : CycleBase(8), field_0x8(new UnkObject_8035973C) {}

Phase::~Phase() {}

bool Phase::fn_802E4798() {
    return field_0x8->Update();
}

} // namespace CheckModule
} // namespace SaveCycle
