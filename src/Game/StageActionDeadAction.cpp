/* StageAction::DeadAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/StageActionManager.h"
#include "Game/StageInfoTable.h"
#include <dolphin/types.h>

namespace StageAction {

DeadAction::DeadAction() : m_state(0) {
    StageActionManager *manager = StageActionManager::Instance();
    manager->m_isLocked = true;
    m_timer = 30;
}

DeadAction::~DeadAction() {}

void DeadAction::Update() {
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
            static const RwRGBA s_black = {0, 0, 0, 0};
            m_state = 1;
            fn_80204874(&s_black);
            fn_80173878(1.0f, 1, 1);
        }
        break;
    case 1:
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Continue, true);
        }
        break;
    }
}

} // namespace StageAction
