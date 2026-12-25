/* SaveCycle::CheckModule::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/UnkObject_8035973C.h"
#include "Game/UnkObject_802E4908.h"
#include <dolphin/card.h>

bool UnkObject_8035973C::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(UnkObject_802E4908::Instance()->m_task);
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
            if (card->Req_Exist()) {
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
        if (card->GetStatus() != 0) {
            break;
        }
        if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
            m_state = 5;
            fn_802E477C(1);
            break;
        }
        m_state = 3;
        // fall through
    case 3:
        switch (card->GetResult()) {
        case TMemoryCardCtrl::RESULT_NO_CARD:
            m_state = 5;
            fn_802E477C(1);
            break;
        case TMemoryCardCtrl::RESULT_WRONG_DEVICE:
            m_state = 5;
            fn_802E477C(5);
            break;
        default:
            m_state = 5;
            fn_802E477C(6);
            break;
        case TMemoryCardCtrl::RESULT_UNFORMATTED:
            m_state = 5;
            fn_802E477C(3);
            break;
        case TMemoryCardCtrl::RESULT_ID_MISMATCH:
            m_state = 5;
            fn_802E477C(7);
            break;
        case TMemoryCardCtrl::RESULT_CORRUPT:
            m_state = 5;
            fn_802E477C(8);
            break;
        case TMemoryCardCtrl::RESULT_NO_SPACE:
            m_state = 5;
            fn_802E477C(4);
            break;
        case TMemoryCardCtrl::RESULT_NO_FILE:
            m_state = 5;
            if (card->CheckEnough()) {
                fn_802E477C(2);
            } else {
                fn_802E477C(4);
            }
            break;
        case TMemoryCardCtrl::RESULT_OK:
        case TMemoryCardCtrl::RESULT_EXIST:
            if (card->Get_Exist() > 0) {
                m_state = 4;
            } else {
                m_state = 5;
                if (card->CheckEnough()) {
                    fn_802E477C(2);
                } else {
                    fn_802E477C(4);
                }
            }
            break;
        case TMemoryCardCtrl::RESULT_WRONG_ENCODING:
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
