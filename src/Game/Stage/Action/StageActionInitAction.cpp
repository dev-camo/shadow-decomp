/* StageAction::InitAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/StageAction.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/StageTriggerEvent.h"
#include <dolphin/types.h>

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

InitAction::State InitAction::s_state;

InitAction::InitAction() {
    g_gameState.currentStage.SetStopped(true);
    g_gameState.frameTime.play.scale = 0.0f;
    s_state = STATE_WAIT;
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    g_gameState.currentStage.SetStopped(true);
}

InitAction::~InitAction() {}

void InitAction::Update() {
    switch (s_state) {
    case STATE_WAIT:
        break;
    case STATE_READY:
        if (g_gameState.currentStage.isTwoPlayer) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Show, true);
        } else if (g_gameState.sequence.isFlashback) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Flashback, true);
        } else {
            StageActionManager::Instance()->ChangeEntry(StageAction::Play, true);
            StageTriggerEvent::Instance()->StartEvent(EVENT_MOVIE_PRE_STAGE);
            FadeManagerSingleton::Instance()->SetAlpha(1.0f);
        }
        break;
    }
}

} // namespace StageAction
