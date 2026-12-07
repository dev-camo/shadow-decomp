/* StageAction::SaveAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/UnkSoundManager_80053164.h"
#include "boost/shared_ptr.hpp"

extern "C" {
/* Loads the message data for name and returns a shared pointer to it (USA 0x8017792C). */
boost::shared_ptr<UnkMessageData_80049E1C> fn_8017792C(const char *name);
}

namespace StageAction {

SaveAction::SaveAction() : m_state(0), m_started(false) {
    fn_801D522C(fn_80053164());
    UnkManager_80074470 *mgr = fn_80074470();
    mgr->field_0x14 = 1;
    fn_80173878(1.0f, 0, 1);
}

SaveAction::~SaveAction() {}

void SaveAction::fn_8017458C() {
    if (!m_started) {
        if (fn_80044E10() == 1) {
            fn_8017792C("Save");
            m_saveTask = new UnkSaveTask_802E3DBC(fn_80046178()->m_levels[16], 2);
            m_started = true;
        }
        return;
    }

    if (m_state != 0) {
        if (fn_802E5810(Sonicteam::System::Singleton<
                        UnkManager_80117514,
                        Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance())) {
            fn_80074470()->fn_80175EEC(16, true);
        }
    } else if (fn_802B8DF0(m_saveTask)) {
        m_state++;
        m_saveTask->m_flags |= 1;
    }
}

} // namespace StageAction
