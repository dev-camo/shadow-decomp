/* StageAction::TimeupAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerManage.h"
#include "Game/StageAction.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_80204874.h"

namespace StageAction {

TimeupAction::TimeupAction() : m_state(0) {
    UnkManager_80074470 *mgr = fn_80074470();
    mgr->field_0x14 = 1;
    fn_800A8D48(fn_80074194());
    fn_800A8CF4(fn_80074194());
    m_timer = 1;
}

TimeupAction::~TimeupAction() {}

void TimeupAction::fn_8017458C() {
    s32 stageIndex = lbl_8057D6A0.field_0xA8.field_0x4;
    fn_800B74B4();
    const UnkRecord_80176C3C *record = &lbl_804C4A18[stageIndex];
    if (record != 0 && (record->field_0x8 & 4) != 0) {
        fn_80074470()->fn_80175EEC(14, true);
        return;
    }

    switch (m_state) {
    case 0:
        m_timer--;
        if (m_timer == 0) {
            m_state = 1;
            static const RwRGBA kBlack = {0, 0, 0, 0};
            fn_80204874(&kBlack);
            fn_80173878(1.0f, 0, 1);
        }
        break;
    case 1:
        if (fn_80044E10() == 1) {
            if (fn_80178B5C(fn_80079808(), 0)->field_0x20.field_0x0 == 0) {
                fn_80074470()->fn_80175EEC(11, true);
            } else {
                fn_80074470()->fn_80175EEC(7, true);
            }
        }
        break;
    }
}

} // namespace StageAction
