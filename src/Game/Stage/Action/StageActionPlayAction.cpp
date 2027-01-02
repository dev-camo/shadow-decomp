/* StageAction::PlayAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageAction.h"
#include "Game/Common/PauseManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/StageStatus.h"
#include "Game/Stage/StageInfoTable.h"
#include <dolphin/types.h>

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

PlayAction::PlayAction() {
    FadeIn(TRUE, 0.0f);
    g_gameState.currentStage.SetStopped(false);
    g_gameState.frameTime.play.scale = 1.0f;
    if ((StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage)->flags &
         StageInfo::FLAG_SPLIT_SCREEN) != 0) {
        g_gameState.splitScreen.screenMode = ScreenMode::LeftRight;
        g_gameState.splitScreen.cameraUnitIndices[0] = 0;
        g_gameState.splitScreen.cameraUnitIndices[1] = 1;
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
        StageStatus::Instance()->m_gauges.Lock(HeroDarkGauges::HERO);
        StageStatus::Instance()->m_gauges.Lock(HeroDarkGauges::DARK);
#endif
    } else {
        g_gameState.splitScreen.screenMode = ScreenMode::Single;
    }
    TPauseManager *pause = TPauseManager::Instance();
    if (pause) {
        pause->Enable();
    }
    g_gameState.sequence.keepBgm = false;
}

PlayAction::~PlayAction() {
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    if ((StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage)->flags &
         StageInfo::FLAG_SPLIT_SCREEN) != 0) {
        StageStatus::Instance()->m_gauges.Unlock(HeroDarkGauges::HERO);
        StageStatus::Instance()->m_gauges.Unlock(HeroDarkGauges::DARK);
    }
#endif
}

void PlayAction::Update() {}

} // namespace StageAction
