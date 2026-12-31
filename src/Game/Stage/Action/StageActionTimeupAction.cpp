/* StageAction::TimeupAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/StageAction.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Player/PlayerManager.h"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

TimeupAction::TimeupAction() : m_state(STATE_COUNTDOWN) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    PlayerManager::Instance()->EndAwake();
    PlayerManager::Instance()->StopChaosControl();
    m_timer = 1;
}

TimeupAction::~TimeupAction() {}

void TimeupAction::Update() {
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage);
    if (record && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Result2P, true);
        return;
    }

    switch (m_state) {
    case STATE_COUNTDOWN:
        m_timer--;
        if (m_timer == 0) {
            m_state = STATE_WAIT_FADE;
            static const RwRGBA kBlack = {0, 0, 0, 0};
            SetFadeColor(&kBlack);
            FadeOut(FALSE, TRUE, 1.0f);
        }
        break;
    case STATE_WAIT_FADE:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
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
