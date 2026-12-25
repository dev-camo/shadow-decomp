/* SaveCycle::CheckModule::Phase and the memory-card check it runs (classes described in
 * Game/SaveCycle.h). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/SaveCycle.h"
#include "Game/TMemoryCardCtrl.h"
#include "Game/SaveCycleCheckModuleImpl.h"
#include "Game/SaveCycleCardTaskOwner.h"
#include <dolphin/card.h>

namespace SaveCycle {
namespace CheckModule {

bool phaseImpl::Update() {
    TMemoryCardCtrl *card = static_cast<TMemoryCardCtrl *>(CardTaskOwner::Instance()->m_task);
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
            SetCheckResult(CHECK_NO_CARD);
            break;
        case CARD_RESULT_WRONGDEVICE:
            m_state = 5;
            SetCheckResult(CHECK_WRONG_DEVICE);
            break;
        case CARD_RESULT_FATAL_ERROR:
        default:
            m_state = 5;
            SetCheckResult(CHECK_FATAL_ERROR);
            break;
        }
        break;
    case 2:
        if (card->GetStatus() != 0) {
            break;
        }
        if (card->DriveErr() == TMemoryCardCtrl::RESULT_NO_CARD) {
            m_state = 5;
            SetCheckResult(CHECK_NO_CARD);
            break;
        }
        m_state = 3;
        // fall through
    case 3:
        switch (card->GetResult()) {
        case TMemoryCardCtrl::RESULT_NO_CARD:
            m_state = 5;
            SetCheckResult(CHECK_NO_CARD);
            break;
        case TMemoryCardCtrl::RESULT_WRONG_DEVICE:
            m_state = 5;
            SetCheckResult(CHECK_WRONG_DEVICE);
            break;
        default:
            m_state = 5;
            SetCheckResult(CHECK_ERROR);
            break;
        case TMemoryCardCtrl::RESULT_UNFORMATTED:
            m_state = 5;
            SetCheckResult(CHECK_UNFORMATTED);
            break;
        case TMemoryCardCtrl::RESULT_ID_MISMATCH:
            m_state = 5;
            SetCheckResult(CHECK_ID_MISMATCH);
            break;
        case TMemoryCardCtrl::RESULT_CORRUPT:
            m_state = 5;
            SetCheckResult(CHECK_CORRUPT);
            break;
        case TMemoryCardCtrl::RESULT_NO_SPACE:
            m_state = 5;
            SetCheckResult(CHECK_NO_SPACE);
            break;
        case TMemoryCardCtrl::RESULT_NO_FILE:
            m_state = 5;
            if (card->CheckEnough()) {
                SetCheckResult(CHECK_NO_FILE);
            } else {
                SetCheckResult(CHECK_NO_SPACE);
            }
            break;
        case TMemoryCardCtrl::RESULT_OK:
        case TMemoryCardCtrl::RESULT_EXIST:
            if (card->Get_Exist() > 0) {
                m_state = 4;
            } else {
                m_state = 5;
                if (card->CheckEnough()) {
                    SetCheckResult(CHECK_NO_FILE);
                } else {
                    SetCheckResult(CHECK_NO_SPACE);
                }
            }
            break;
        case TMemoryCardCtrl::RESULT_WRONG_ENCODING:
            m_state = 5;
            SetCheckResult(CHECK_WRONG_ENCODING);
            break;
        }
        break;
    case 4:
        SetCycleSucceeded(true);
        SetCheckResult(CHECK_OK);
        return false;
    case 5:
        SetCycleSucceeded(false);
        return false;
    }

    return true;
}

phaseImpl::phaseImpl() : m_state(0), m_probeResult(0) {}

Phase::Phase() : CycleBase(MODE_CHECK_MODULE), m_impl(new phaseImpl) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

} // namespace CheckModule
} // namespace SaveCycle
