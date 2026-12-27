/* StageAction::TimeupAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/StageActionManager.h"
#include "Game/StageStatus.h"
#include "Game/StageInfoTable.h"
#include "Game/PlayerManager.h"

namespace StageAction {

TimeupAction::TimeupAction() : m_state(0) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    PlayerManager::Instance()->EndAwake();
    PlayerManager::Instance()->StopChaosControl();
    m_timer = 1;
}

TimeupAction::~TimeupAction() {}

void TimeupAction::Update() {
    const StageInfo *record =
        StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stageIndex);
    if (record != 0 && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Result2P, true);
        return;
    }

    switch (m_state) {
    case 0:
        m_timer--;
        if (m_timer == 0) {
            m_state = 1;
            static const RwRGBA kBlack = {0, 0, 0, 0};
            fn_80204874(&kBlack);
            fn_80173878(1.0f, 0, 1);
        }
        break;
    case 1:
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            if (StageStatus::Instance()->GetPlayer(0)->m_lives.m_count == 0) {
                StageActionManager::Instance()->ChangeEntry(StageAction::TryAgain, true);
            } else {
                StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
            }
        }
        break;
    }
}

} // namespace StageAction
