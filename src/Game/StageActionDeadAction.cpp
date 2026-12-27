/* StageAction::DeadAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/GameState.h"
#include "Game/Fade.h"
#include "Game/StageActionManager.h"
#include "Game/StageInfoTable.h"
#include <dolphin/types.h>

using SonicteamUSA::System::Fade::FadeManager;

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
            SetFadeColor(&s_black);
            FadeOut(TRUE, TRUE, 1.0f);
        }
        break;
    case 1:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Continue, true);
        }
        break;
    }
}

} // namespace StageAction
