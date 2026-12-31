/* StageAction::SaveAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/System/Singleton.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/Sequence/StageSequencePlayHard.h"
#include "Game/System/Render.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/Sound/AudioManager.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

SaveAction::SaveAction() : m_state(0), m_started(false) {
    AudioManager::Instance()->StopBGM();
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    FadeOut(FALSE, TRUE, 1.0f);
}

SaveAction::~SaveAction() {}

void SaveAction::Update() {
    if (!m_started) {
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            LoadStageMessageDisp("Save");
            m_saveTask = new SaveCycle::CycleTask(
                RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows),
                SaveCycle::MODE_SAVE);
            m_started = true;
        }
        return;
    }

    if (m_state != 0) {
        if (Sonicteam::System::Singleton<SaveMessageManager, Sonicteam::System::CreateStatic<
                                                                 SaveMessageManager> >::Instance()
                ->IsHidden()) {
            StageActionManager::Instance()->ChangeEntry(StageAction::End, true);
        }
    } else if (m_saveTask->IsCycleFinished()) {
        m_state++;
        m_saveTask->Finish();
    }
}

} // namespace StageAction
