/* StageAction::EventAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/PlayerManage.h"
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkSoundManager_80053164.h"

namespace {
/* Cached sound-restriction mode saved in EventAction::EventAction and passed to fn_801D4DF0 in
 * EventAction::~EventAction (USA .sbss 0x805EFC18; name inferred). */
int s_soundMode;
} // namespace

namespace StageAction {

EventAction::EventAction() {
    fn_800A8CF4(UnkManager_80074194::Instance());
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);

    lbl_8057D6A0.field_0xC.field_0x10 = 0.0f;
    lbl_8057D6A0.field_0x60.field_0x0 = 0;
    if (lbl_805EF9F4 != 0) {
        TPauseManager *pause = lbl_805EF9F4;
        fn_801E2F28(pause);
        fn_801E2EDC(pause);
        pause->field_0x30 = 0;
    }

    s_soundMode = (UnkObject_801723E0::Instance()->field_0x0 == 0) ? 1 : 0;
    fn_801D4E20(UnkSoundManagerSingleton_80053164::Instance(), s_soundMode);
    fn_80058B38(UnkManagerSingleton_800522A8::Instance());
    fn_800A8D9C(UnkManager_80074194::Instance());

    UnkState_8016F0CC *sub = &UnkManager_80079808::Instance()->field_0x70C;
    fn_8016F0B4(sub, 0);
    fn_8016F0B4(sub, 1);

    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2C = 1;
    fn_801FAAB4(UnkManager_80109D64::Instance());
    msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 1;

    m_savedFlag = lbl_8057D6A0.field_0x148.field_0x0[0];
    lbl_8057D6A0.field_0x148.field_0x0[0] = 0;
}

EventAction::~EventAction() {
    UnkState_8016F0CC *sub = &UnkManager_80079808::Instance()->field_0x70C;
    fn_8016F094(sub, 0);
    fn_8016F094(sub, 1);

    fn_801D4DF0(UnkSoundManagerSingleton_80053164::Instance(), s_soundMode);
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
    fn_800A8DFC(UnkManager_80074194::Instance());
    fn_801FAAA4(UnkManager_80109D64::Instance());
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 0;
    lbl_8057D6A0.field_0x148.field_0x0[0] = m_savedFlag;
}

void EventAction::fn_8017458C() {}

} // namespace StageAction
