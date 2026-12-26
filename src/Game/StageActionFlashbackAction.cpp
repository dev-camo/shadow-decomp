/* StageAction::FlashbackAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/StageAction.h"
#include "Game/StageManager.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/StageSequenceManager.h"
#include "Game/PlayerManager.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/AudioManager.h"

namespace StageAction {

FlashbackAction::FlashbackAction() : m_state(0) {
    PlayerManager::Instance()->EndAwake();
    g_gameState.currentStage.SetStopped(true);

    g_gameState.frameTime.play.scale = 0.0f;
    g_gameState.splitScreen.screenMode = 0;
    TPauseManager *pause = TPauseManager::Instance();
    if (pause != 0) {
        pause->Disable();
    }

    AudioManager::Instance()->SetMute();
    fn_80058B38(UnkManagerSingleton_800522A8::Instance());
    PlayerManager::Instance()->HidePlayers();
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->m_drawEnabled = 1;
    UnkManager_80109D64::Instance()->Disable();
    msg = UnkManager_80109D64::Instance();
    msg->m_useCutsceneLayout = 1;
}

FlashbackAction::~FlashbackAction() {
    AudioManager::Instance()->ReleaseMute();
    g_gameState.frameTime.play.scale = 1.0f;
    PlayerManager::Instance()->ShowPlayers();
    UnkManager_80109D64::Instance()->Enable();
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->m_useCutsceneLayout = 0;
}

void FlashbackAction::fn_8017458C() {
    switch (m_state) {
    case 0:
        if (UnkObject_801723E0::Instance()->field_0x0 != 0) {
            break;
        }
        m_entry = g_stageSequenceArgs.m_flashbackQueue.Front();
        if (m_entry != 0 && m_entry->stageId != 0) {
            if (m_entry->stageId == g_gameState.currentStage.stageId) {
                m_state = 1;
            } else {
                UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, true);
            }
        } else {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, true);
        }
        break;
    case 1:
        if (fn_80177CB8()) {
            UnkObject_801723E0::Instance()->StartEvent(m_entry->eventId);
            g_stageSequenceArgs.m_flashbackQueue.Pop();
            m_state = 0;
        }
        break;
    }
}

} // namespace StageAction
