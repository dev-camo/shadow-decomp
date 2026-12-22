/* StageAction::FlashbackAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/PlayerManage.h"
#include "Game/StageAction.h"
#include "Game/StageManager.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/StageSequenceManager.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkSoundManager_80053164.h"

namespace StageAction {

FlashbackAction::FlashbackAction() : m_state(0) {
    fn_800A8D48(UnkManager_80074194::Instance());
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);

    lbl_8057D6A0.field_0xC.field_0x10 = 0.0f;
    lbl_8057D6A0.field_0x60.field_0x0 = 0;
    if (lbl_805EF9F4 != 0) {
        TPauseManager *pause = lbl_805EF9F4;
        fn_801E2F28(pause);
        fn_801E2EDC(pause);
        pause->field_0x30 = 0;
    }

    fn_801D4E78(UnkSoundManagerSingleton_80053164::Instance());
    fn_80058B38(UnkManagerSingleton_800522A8::Instance());
    fn_800A8D9C(UnkManager_80074194::Instance());
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2C = 1;
    fn_801FAAB4(UnkManager_80109D64::Instance());
    msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 1;
}

FlashbackAction::~FlashbackAction() {
    fn_801D4E50(UnkSoundManagerSingleton_80053164::Instance());
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
    fn_800A8DFC(UnkManager_80074194::Instance());
    fn_801FAAA4(UnkManager_80109D64::Instance());
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 0;
}

void FlashbackAction::fn_8017458C() {
    switch (m_state) {
    case 0:
        if (UnkObject_801723E0::Instance()->field_0x0 != 0) {
            break;
        }
        m_entry = lbl_80584720.m_flashbackQueue.Front();
        if (m_entry != 0 && m_entry->stageId != 0) {
            if (m_entry->stageId == lbl_8057D6A0.field_0xA8.field_0x0) {
                m_state = 1;
            } else {
                UnkManager_80074470::Instance()->fn_80175EEC(16, true);
            }
        } else {
            UnkManager_80074470::Instance()->fn_80175EEC(16, true);
        }
        break;
    case 1:
        if (fn_80177CB8()) {
            fn_8017430C(UnkObject_801723E0::Instance(), m_entry->eventId);
            lbl_80584720.m_flashbackQueue.Pop();
            m_state = 0;
        }
        break;
    }
}

} // namespace StageAction
