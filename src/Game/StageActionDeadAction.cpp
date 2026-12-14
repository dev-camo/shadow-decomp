/* StageAction::DeadAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/fn_80204874.h"
#include <dolphin/types.h>

/* Indexes lbl_804C4A18[0x3B] unchecked (caller must ensure index is in 0..0x3A). */
static inline const UnkRecord_80176C3C *GetStageRecordPtr(UnkObject_800B74B4 * /* object */,
                                                          s32 index) {
    return &lbl_804C4A18[index];
}

namespace StageAction {

DeadAction::DeadAction() : m_state(0) {
    UnkManager_80074470 *manager = fn_80074470();
    manager->field_0x14 = true;
    m_timer = 30;
}

DeadAction::~DeadAction() {}

} // namespace StageAction

void fn_80204874(const RwRGBA *color) {
    UnkManagerSingleton_80044254::Instance()->SetColor(color);
}

namespace StageAction {

void DeadAction::fn_8017458C() {
    const UnkRecord_80176C3C *record =
        GetStageRecordPtr(fn_800B74B4(), lbl_8057D6A0.field_0xA8.field_0x4);
    if (record != 0 && (record->field_0x8 & 4) != 0) {
        fn_80074470()->fn_80175EEC(14, true);
        return;
    }

    switch (m_state) {
    case 0:
        m_timer--;
        if (m_timer == 0) {
            static const RwRGBA s_black = {0, 0, 0, 0};
            m_state = 1;
            fn_80204874(&s_black);
            fn_80173878(1.0f, 1, 1);
        }
        break;
    case 1:
        if (fn_80044E10() == 1) {
            fn_80074470()->fn_80175EEC(8, true);
        }
        break;
    }
}

} // namespace StageAction
