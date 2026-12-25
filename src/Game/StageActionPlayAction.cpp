/* StageAction::PlayAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include <dolphin/types.h>

namespace StageAction {

PlayAction::PlayAction() {
    fn_80173834(0.0f, 1);
    g_gameState.currentStage.SetStopped(false);
    g_gameState.frameTime.playTimeScale = 1.0f;
    if ((UnkObject_800B74B4::Instance()->GetRecord(g_gameState.currentStage.stageIndex)->field_0x8 &
         2) != 0) {
        g_gameState.splitScreen.screenMode = 1;
        g_gameState.splitScreen.cameraUnitIndices[0] = 0;
        g_gameState.splitScreen.cameraUnitIndices[1] = 1;
#if !defined(VERSION_GUPE8P)
        fn_8016F0B4(&UnkManager_80079808::Instance()->field_0x70C, 0);
        fn_8016F0B4(&UnkManager_80079808::Instance()->field_0x70C, 1);
#endif
    } else {
        g_gameState.splitScreen.screenMode = 0;
    }
    TPauseManager *pause = TPauseManager::Instance();
    if (pause != 0) {
        pause->Enable();
    }
    g_gameState.sequence.keepBgm = false;
}

PlayAction::~PlayAction() {
#if !defined(VERSION_GUPE8P)
    if ((UnkObject_800B74B4::Instance()->GetRecord(g_gameState.currentStage.stageIndex)->field_0x8 &
         2) != 0) {
        fn_8016F094(&UnkManager_80079808::Instance()->field_0x70C, 0);
        fn_8016F094(&UnkManager_80079808::Instance()->field_0x70C, 1);
    }
#endif
}

void PlayAction::fn_8017458C() {}

} // namespace StageAction
