/* StageAction::SaveAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/SaveMessageManager.h"
#include "Game/TMessageDisp.h"
#include "Game/AudioManager.h"
#include "boost/shared_ptr.hpp"

namespace StageAction {

SaveAction::SaveAction() : m_state(0), m_started(false) {
    AudioManager::Instance()->StopBGM();
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 1;
    fn_80173878(1.0f, 0, 1);
}

SaveAction::~SaveAction() {}

void SaveAction::fn_8017458C() {
    if (!m_started) {
        if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
            fn_8017792C("Save");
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
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, true);
        }
    } else if (m_saveTask->IsCycleFinished()) {
        m_state++;
        m_saveTask->Finish();
    }
}

} // namespace StageAction
