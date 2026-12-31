/* StageAction::EventAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/Bullet/BulletManagerTask.h"
#include "Game/Event/StageAction.h"
#include "Game/Common/TPauseManager.h"
#include "Game/Event/EventControl.h"
#include "Game/GameState/GameState.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Common/MessageManager.h"
#include "Game/Sound/AudioManager.h"

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace {
/* Whether the running event mutes the sound effects: set in EventAction::EventAction and passed to
 * AudioManager::ReleaseMuteForEvent in EventAction::~EventAction (USA (GUPE8P) .sbss 0x805EFC18;
 * name inferred). */
AudioManager::EventMute s_eventMute;
} // namespace

namespace StageAction {

EventAction::EventAction() {
    PlayerManager::Instance()->StopChaosControl();
    g_gameState.currentStage.SetStopped(true);

    g_gameState.frameTime.play.scale = 0.0f;
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    TPauseManager *pause = TPauseManager::Instance();
    if (pause) {
        pause->Disable();
    }

    s_eventMute = (EventControl::Instance()->m_manager == 0) ? AudioManager::EVENT_MUTE_OFF
                                                             : AudioManager::EVENT_MUTE_ON;
    AudioManager::Instance()->SetMuteForEvent(s_eventMute);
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

    AudioManager::Instance()->ReleaseMuteForEvent(s_eventMute);
    g_gameState.frameTime.play.scale = 1.0f;
    PlayerManager::Instance()->ShowPlayers();
    MessageManager::Instance()->Enable();
    MessageManager *manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = false;
    g_gameState.displayFlags.isShown[0] = m_savedIsShown;
}

void EventAction::Update() {}

} // namespace StageAction
