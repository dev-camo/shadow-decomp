/* StageAction::DeadAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/StageAction.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/StageInfoTable.h"
#include <dolphin/types.h>

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

DeadAction::DeadAction() : m_state(STATE_COUNTDOWN) {
    StageActionManager *manager = StageActionManager::Instance();
    manager->m_isLocked = true;
    m_timer = 30;
}

DeadAction::~DeadAction() {}

void DeadAction::Update() {
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage);
    if (record && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Result2P, true);
        return;
    }

    switch (m_state) {
    case STATE_COUNTDOWN:
        m_timer--;
        if (m_timer == 0) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            m_state = STATE_WAIT_FADE;
            SetFadeColor(&s_black);
            FadeOut(TRUE, TRUE, 1.0f);
        }
        break;
    case STATE_WAIT_FADE:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Continue, true);
        }
        break;
    }
}

} // namespace StageAction
