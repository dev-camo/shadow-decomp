/* StageAction::EndAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TOneFileAsyncManager.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8003A840.h"
#include <dolphin/types.h>

namespace StageAction {

EndAction::EndAction() : m_flag(0), m_timer(10) {
    fn_80173878(1.0f, 0, 1);
    UnkManager_80074470 *manager = UnkManager_80074470::Instance();
    manager->field_0x14 = true;
    TPauseManager *pause = fn_800BADE8();
    fn_801E2F28(pause);
    fn_801E2EDC(pause);
    pause->field_0x30 = 0;
    UnkManager_8003A840 *render = UnkManager_8003A840::Instance();
    render->field_0x1810 = 1;
    fn_801D4E78(UnkSoundManagerSingleton_80053164::Instance());
}

EndAction::~EndAction() {
    fn_801D4E50(UnkSoundManagerSingleton_80053164::Instance());
    lbl_8057D6A0.field_0x60.field_0x0 = 0;
    fn_80178778(fn_80177D14());
}

void EndAction::fn_8017458C() {
    if (fn_80044E10() == 1) {
        if (fn_8025D104(UnkManagerSingleton_80014B90::Instance(), 2) ||
            !fn_8004D4D4(TOneFileAsyncManagerSingleton::Instance()) || lbl_805EE194 != 0) {
            if (!m_flag) {
                m_flag = 1;
            }
            m_timer = 10;
        } else {
            m_timer--;
            if (m_timer == 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(1, false);
                UnkManager_80074470 *manager = UnkManager_80074470::Instance();
                manager->field_0x14 = false;
                m_timer = 10;
            }
        }
    }
}

} // namespace StageAction
