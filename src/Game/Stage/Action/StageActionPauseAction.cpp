/* StageAction::PauseAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Event/StageAction.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/AudioManager.h"

namespace StageAction {

PauseAction::PauseAction() {
    g_gameState.currentStage.SetStopped(true);
    AudioManager::Instance()->SetPause(AudioManager::PAUSE_GAME);
}

PauseAction::~PauseAction() {
    AudioManager::Instance()->ReleasePause();
}

void PauseAction::Update() {}

} // namespace StageAction
