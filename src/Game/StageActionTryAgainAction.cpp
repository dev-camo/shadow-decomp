/* StageAction::TryAgainAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GiGameOver.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/StageActionManager.h"
#include "Game/SaveMessageManager.h"
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/AudioManager.h"
#include "Game/fn_803560C8.h"
#include "Game/PlayerManager.h"
#include "Game/UnkManager_80109D64.h"

namespace StageAction {

TryAgainAction::TryAgainAction() : m_state(0) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    g_gameState.currentStage.SetStopped(true);
    g_gameState.frameTime.play.scale = 0.0f;
    UnkManager_80109D64::Instance()->Disable();
    mgr = StageActionManager::Instance();
    mgr->m_endMode = StageBase::EndMode::Exit;
    PlayerManager::Instance()->StopChaosControl();
}

TryAgainAction::~TryAgainAction() {
    g_gameState.frameTime.play.scale = 1.0f;
    UnkManager_80109D64::Instance()->Enable();
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = false;
    GiGameOver::Close();
}

void TryAgainAction::Update() {
    if (g_gameState.sequence.isHardMode) {
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        save->field_0x0.field_0x30.progress.field_0x6C = 0;
        StageActionManager::Instance()->ChangeEntry(StageAction::Save, true);
        StageActionManager *mgr = StageActionManager::Instance();
        mgr->m_endMode = StageBase::EndMode::Exit;
        return;
    }

    const StageInfo *record =
        StageInfoTable::Instance()->GetRecord(g_gameState.currentStage.stageIndex);

    switch (m_state) {
    case 0:
        if (GiGameOver::Create()) {
            m_selection = true;
            GiGameOver::SetChoice(m_selection);
            m_state = 1;
        } else {
            m_state = 4;
        }
        break;
    case 1:
        if (!GiGameOver::IsBusy() &&
            Sonicteam::System::Singleton<SaveMessageManager, Sonicteam::System::CreateStatic<
                                                                 SaveMessageManager> >::Instance()
                ->IsHidden()) {
            bool up = false;
            bool down = false;
            bool confirm = false;
            if (IsButtonSetTriggered(5, 4)) {
                up = true;
            } else if (IsButtonSetTriggered(6, 4)) {
                down = true;
            } else if (IsButtonSetTriggered(0, 4) || IsButtonSetTriggered(1, 4)) {
                confirm = true;
            }
            if (record != 0 && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
                if (IsButtonSetTriggered(5, 5)) {
                    up = true;
                } else if (IsButtonSetTriggered(6, 5)) {
                    down = true;
                } else if (IsButtonSetTriggered(0, 5) || IsButtonSetTriggered(1, 5)) {
                    confirm = true;
                }
            }
            if (!m_selection && up) {
                m_selection = true;
                GiGameOver::SetChoice(m_selection);
                AudioManager::Instance()->Play(0xE002, 0, 0);
            } else if (m_selection && down) {
                m_selection = false;
                GiGameOver::SetChoice(m_selection);
                AudioManager::Instance()->Play(0xE002, 0, 0);
            } else if (confirm) {
                AudioManager::Instance()->Play(0xE003, 0, 0);
                GiGameOver::Confirm();
                m_state = 2;
            }
        }
        break;
    case 2:
        if (!GiGameOver::IsBusy()) {
            if (record != 0 && (record->flags & StageInfo::FLAG_TWO_PLAYER) != 0) {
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
            m_state = 3;
        }
        break;
    case 4:
        StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        break;
    }
}

} // namespace StageAction
