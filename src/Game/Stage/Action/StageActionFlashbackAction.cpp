/* StageAction::FlashbackAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/Bullet/BulletManagerTask.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/StageManager.h"
#include "Game/Common/TPauseManager.h"
#include "Game/Event/EventControl.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Sound/AudioManager.h"

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

FlashbackAction::FlashbackAction() : m_state(STATE_POLL_QUEUE) {
    PlayerManager::Instance()->EndAwake();
    g_gameState.currentStage.SetStopped(true);

    g_gameState.frameTime.play.scale = 0.0f;
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    TPauseManager *pause = TPauseManager::Instance();
    if (pause) {
        pause->Disable();
    }

    AudioManager::Instance()->SetMute();
    BulletManagerSingleton::Instance()->Clear();
    PlayerManager::Instance()->HidePlayers();
    MessageManager *manager = MessageManager::Instance();
    manager->m_drawEnabled = true;
    MessageManager::Instance()->Disable();
    manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = true;
}

FlashbackAction::~FlashbackAction() {
    AudioManager::Instance()->ReleaseMute();
    g_gameState.frameTime.play.scale = 1.0f;
    PlayerManager::Instance()->ShowPlayers();
    MessageManager::Instance()->Enable();
    MessageManager *manager = MessageManager::Instance();
    manager->m_useCutsceneLayout = false;
}

void FlashbackAction::Update() {
    switch (m_state) {
    case STATE_POLL_QUEUE:
        if (EventControl::Instance()->m_manager != 0) {
            break;
        }
        m_entry = g_stageSequenceArgs.m_flashbackQueue.Front();
        if (m_entry && m_entry->stageNumber != 0) {
            if (m_entry->stageNumber == g_gameState.currentStage.stageNumber) {
                m_state = STATE_WAIT_LAUNCH;
            } else {
                StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
            }
        } else {
            StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        }
        break;
    case STATE_WAIT_LAUNCH:
        if (IsStageDataLoaded()) {
            EventControl::Instance()->StartEvent(m_entry->eventId);
            g_stageSequenceArgs.m_flashbackQueue.Pop();
            m_state = STATE_POLL_QUEUE;
        }
        break;
    }
}

} // namespace StageAction
