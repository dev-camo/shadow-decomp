/* StageAction::SaveAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/Render.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80117514.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkSoundManager_80053164.h"
#include "boost/shared_ptr.hpp"

namespace StageAction {

SaveAction::SaveAction() : m_state(0), m_started(false) {
    fn_801D522C(UnkSoundManagerSingleton_80053164::Instance());
    UnkManager_80074470 *mgr = UnkManager_80074470::Instance();
    mgr->field_0x14 = 1;
    fn_80173878(1.0f, 0, 1);
}

SaveAction::~SaveAction() {}

void SaveAction::fn_8017458C() {
    if (!m_started) {
        if (fn_80044E10() == 1) {
            fn_8017792C("Save");
            m_saveTask =
                new SaveCycle::CycleTask(UnkLayerManager_80046178::Instance()->GetLevel(16), 2);
            m_started = true;
        }
        return;
    }

    if (m_state != 0) {
        if (fn_802E5810(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance())) {
            UnkManager_80074470::Instance()->fn_80175EEC(16, true);
        }
    } else if (fn_802B8DF0(m_saveTask)) {
        m_state++;
        m_saveTask->m_flags |= 1;
    }
}

} // namespace StageAction
