/* StageAction::InitAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include <dolphin/types.h>

extern "C" {
/* Lazily returns the static manager pointer at USA .sbss 0x805EF3E8 (never null). */
void *fn_80178678(void);
/* Queries UnkManager_801D3140 and requests stage action 4 when active (USA 0x8025DBC0; manager
 * must be non-null). */
void fn_8025DBC0(void *manager, int arg1);
}

/* Stage init state read by InitAction::fn_8017458C and set to 1 by fn_80176C84.cpp. */
s32 lbl_805EFC20;

namespace StageAction {

InitAction::InitAction() {
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
    lbl_8057D6A0.field_0x1C = 0.0f;
    lbl_805EFC20 = 0;
    lbl_8057D6A0.field_0x60.field_0x0 = 0;
    fn_80203970(&lbl_8057D6A0.field_0xA8, true);
}

InitAction::~InitAction() {}

void InitAction::fn_8017458C() {
    switch (lbl_805EFC20) {
    case 0:
        break;
    case 1:
        if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
            fn_80074470()->fn_80175EEC(12, true);
        } else if (lbl_8057D6A0.field_0x126 != 0) {
            fn_80074470()->fn_80175EEC(13, true);
        } else {
            fn_80074470()->fn_80175EEC(3, true);
            fn_8025DBC0(fn_80178678(), 0);
            fn_80044648(fn_80044254(), 1.0f);
        }
        break;
    }
}

} // namespace StageAction
