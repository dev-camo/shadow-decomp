/* StageAction::SaveAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageManager.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/StageActionManager.h"
#include "Game/SaveMessageManager.h"
#include "Game/TMessageDisp.h"
#include "Game/AudioManager.h"
#include "boost/shared_ptr.hpp"

namespace StageAction {

SaveAction::SaveAction() : m_state(0), m_started(false) {
    AudioManager::Instance()->StopBGM();
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    fn_80173878(1.0f, 0, 1);
}

SaveAction::~SaveAction() {}

void SaveAction::Update() {
    if (!m_started) {
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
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
