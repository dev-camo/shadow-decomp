/* StageAction::EventAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/EventControl.h"
#include "Game/GameState.h"
#include "Game/PlayerManager.h"
#include "Game/StageStatus.h"
#include "Game/MessageManager.h"
#include "Game/AudioManager.h"

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace {
/* Cached sound-restriction mode saved in EventAction::EventAction and passed to
 * AudioManager::ReleaseMuteForEvent in EventAction::~EventAction (USA (GUPE8P) .sbss 0x805EFC18;
 * name inferred). */
int s_soundMode;
} // namespace

namespace StageAction {

EventAction::EventAction() {
    PlayerManager::Instance()->StopChaosControl();
    g_gameState.currentStage.SetStopped(true);

    g_gameState.frameTime.play.scale = 0.0f;
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    TPauseManager *pause = TPauseManager::Instance();
    if (pause != 0) {
        pause->Disable();
    }

    s_soundMode = (EventControl::Instance()->m_manager == 0) ? 1 : 0;
    AudioManager::Instance()->SetMuteForEvent(s_soundMode);
    BulletManagerSingleton::Instance()->Clear();
    PlayerManager::Instance()->HidePlayers();

    HeroDarkGauges *gauges = &StageStatus::Instance()->m_gauges;
    gauges->Lock(HeroDarkGauges::HERO);
    gauges->Lock(HeroDarkGauges::DARK);

    MessageManager *manager = MessageManager::Instance();
    manager->m_drawEnabled = true;
    MessageManager::Instance()->Disable();
    manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = true;

    m_savedIsShown = g_gameState.displayFlags.isShown[0];
    g_gameState.displayFlags.isShown[0] = 0;
}

EventAction::~EventAction() {
    HeroDarkGauges *gauges = &StageStatus::Instance()->m_gauges;
    gauges->Unlock(HeroDarkGauges::HERO);
    gauges->Unlock(HeroDarkGauges::DARK);

    AudioManager::Instance()->ReleaseMuteForEvent(s_soundMode);
    g_gameState.frameTime.play.scale = 1.0f;
    PlayerManager::Instance()->ShowPlayers();
    MessageManager::Instance()->Enable();
    MessageManager *manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = false;
    g_gameState.displayFlags.isShown[0] = m_savedIsShown;
}

void EventAction::Update() {}

} // namespace StageAction
