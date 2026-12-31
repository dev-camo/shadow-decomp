/* StageAction::TryAgainAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GameInfo/GiGameOver.h"
#include "Game/System/Singleton.h"
#include "Game/Event/StageAction.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/PadButtonSet.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/MessageManager.h"

namespace StageAction {

TryAgainAction::TryAgainAction() : m_state(STATE_CREATE_MENU) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    g_gameState.currentStage.SetStopped(true);
    g_gameState.frameTime.play.scale = 0.0f;
    MessageManager::Instance()->Disable();
    mgr = StageActionManager::Instance();
    mgr->m_endMode = StageBase::EndMode::Exit;
    PlayerManager::Instance()->StopChaosControl();
}

TryAgainAction::~TryAgainAction() {
    g_gameState.frameTime.play.scale = 1.0f;
    MessageManager::Instance()->Enable();
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = false;
    GiGameOver::Close();
}

void TryAgainAction::Update() {
    if (g_gameState.sequence.isHardMode) {
        SaveData *save = SaveData::Instance();
        save->m_current.game.progress.hardModeClearedStageCount = 0;
        StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
        StageActionManager *mgr = StageActionManager::Instance();
        mgr->m_endMode = StageBase::EndMode::Exit;
        return;
    }

    const StageInfo *record = StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stage);

    switch (m_state) {
    case STATE_CREATE_MENU:
        if (GiGameOver::Create()) {
            m_selection = true;
            GiGameOver::SetChoice(m_selection);
            m_state = STATE_SELECT;
        } else {
            m_state = STATE_NO_MENU;
        }
        break;
    case STATE_SELECT:
        if (!GiGameOver::IsBusy() &&
            Sonicteam::System::Singleton<SaveMessageManager, Sonicteam::System::CreateStatic<
                                                                 SaveMessageManager> >::Instance()
                ->IsHidden()) {
            bool left = false;
            bool right = false;
            bool confirm = false;
            if (IsButtonSetPressed(BUTTON_SET_LEFT, 4)) {
                left = true;
            } else if (IsButtonSetPressed(BUTTON_SET_RIGHT, 4)) {
                right = true;
            } else if (IsButtonSetPressed(BUTTON_SET_START, 4) ||
                       IsButtonSetPressed(BUTTON_SET_DECIDE, 4)) {
                confirm = true;
            }
            if (record && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
                if (IsButtonSetPressed(BUTTON_SET_LEFT, 5)) {
                    left = true;
                } else if (IsButtonSetPressed(BUTTON_SET_RIGHT, 5)) {
                    right = true;
                } else if (IsButtonSetPressed(BUTTON_SET_START, 5) ||
                           IsButtonSetPressed(BUTTON_SET_DECIDE, 5)) {
                    confirm = true;
                }
            }
            if (!m_selection && left) {
                m_selection = true;
                GiGameOver::SetChoice(m_selection);
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
            } else if (m_selection && right) {
                m_selection = false;
                GiGameOver::SetChoice(m_selection);
                AudioManager::Instance()->Play(SE_SY02_CURSOL, 0, 0);
            } else if (confirm) {
                AudioManager::Instance()->Play(SE_SY03_OK, 0, 0);
                GiGameOver::Confirm();
                m_state = STATE_WAIT_CLOSE;
            }
        }
        break;
    case STATE_WAIT_CLOSE:
        if (!GiGameOver::IsBusy()) {
            if (record && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
                StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
                if (m_selection) {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Clear;
                } else {
                    StageActionManager *mgr = StageActionManager::Instance();
                    mgr->m_endMode = StageBase::EndMode::Exit;
                }
            } else if (m_selection) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Restart, true);
            } else {
                StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
            }
            m_state = STATE_DONE;
        }
        break;
    case STATE_NO_MENU:
        StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        break;
    }
}

} // namespace StageAction
