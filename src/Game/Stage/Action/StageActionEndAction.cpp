/* StageAction::EndAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageAction.h"
#include "Game/Stage/StageManager.h"
#include "Game/System/OneFileAsyncManager.h"
#include "Game/Common/PauseManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/OneFile.h"
#include "Game/System/InitManager.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/LandManager.h"
#include <dolphin/types.h>

using SonicteamUSA::System::Fade::FadeManager;

namespace ScreenMode = SonicteamUSA::System::Camera::ScreenMode;

namespace StageAction {

EndAction::EndAction() : m_flag(0), m_timer(10) {
    FadeOut(FALSE, TRUE, 1.0f);
    StageActionManager::Instance()->SetLocked(true);
    TPauseManager::Instance()->Disable();
    LandManager::Instance()->SetLoadingStopped(true);
    AudioManager::Instance()->SetMute();
}

EndAction::~EndAction() {
    AudioManager::Instance()->ReleaseMute();
    g_gameState.splitScreen.screenMode = ScreenMode::Single;
    GetStageManager()->RequestFinalize();
}

void EndAction::Update() {
    if (GetFadeState() == FadeManager::STATE_COVERED) {
        if (InitManagerSingleton::Instance()->HasActive(InitManager::KIND_2) ||
            TOneFileAsyncManagerSingleton::Instance()->IsEmpty() == false ||
            g_oneFileLoadCount != 0) {
            if (!m_flag) {
                m_flag = 1;
            }
            m_timer = 10;
            return;
        }
        m_timer--;
        if (m_timer == 0) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Reset, false);
            StageActionManager::Instance()->SetLocked(false);
            m_timer = 10;
        }
    }
}

} // namespace StageAction
