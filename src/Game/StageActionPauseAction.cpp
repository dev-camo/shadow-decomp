/* StageAction::PauseAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/GameState.h"
#include "Game/AudioManager.h"

namespace StageAction {

PauseAction::PauseAction() {
    g_gameState.currentStage.SetStopped(true);
    AudioManager::Instance()->SetPause(AudioManager::PAUSE_GAME);
}

PauseAction::~PauseAction() {
    AudioManager::Instance()->ReleasePause();
}

void PauseAction::fn_8017458C() {}

} // namespace StageAction
