/* StageAction::PlayAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include <dolphin/types.h>

/* Indexes lbl_804C4A18[0x3B] unchecked (caller must ensure index is in 0..0x3A). */
static inline const UnkRecord_80176C3C &GetStageRecord(UnkObject_800B74B4 * /* object */,
                                                       s32 index) {
    return lbl_804C4A18[index];
}

namespace StageAction {

PlayAction::PlayAction() {
    fn_80173834(0.0f, 1);
    fn_80203970(&lbl_8057D6A0.field_0xA8, false);
    lbl_8057D6A0.field_0xC.field_0x10 = 1.0f;
    if ((GetStageRecord(fn_800B74B4(), lbl_8057D6A0.field_0xA8.field_0x4).field_0x8 & 2) != 0) {
        lbl_8057D6A0.field_0x60.field_0x0 = 1;
        lbl_8057D6A0.field_0x60.field_0x4[0] = 0;
        lbl_8057D6A0.field_0x60.field_0x4[1] = 1;
#if !defined(VERSION_GUPE8P)
        fn_8016F0B4(&fn_80079808()->field_0x70C, 0);
        fn_8016F0B4(&fn_80079808()->field_0x70C, 1);
#endif
    } else {
        lbl_8057D6A0.field_0x60.field_0x0 = 0;
    }
    if (lbl_805EF9F4 != 0) {
        lbl_805EF9F4->field_0x30 = 1;
    }
    lbl_8057D6A0.field_0xCC.field_0x58 = 0;
}

PlayAction::~PlayAction() {
#if !defined(VERSION_GUPE8P)
    if ((GetStageRecord(fn_800B74B4(), lbl_8057D6A0.field_0xA8.field_0x4).field_0x8 & 2) != 0) {
        fn_8016F094(&fn_80079808()->field_0x70C, 0);
        fn_8016F094(&fn_80079808()->field_0x70C, 1);
    }
#endif
}

void PlayAction::fn_8017458C() {}

} // namespace StageAction
