/* StageStaffroll (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/StageManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80044254.h"

extern "C" {
void fn_802BEB90(void);
/* Returns non-zero (1) when the staffroll singleton (lbl_805F0D60) is null (USA 0x80342388). */
int fn_80342388(void);
/* Allocates and constructs the staffroll singleton (lbl_805F0D60) if null, forwarding (arg0, arg1)
 * to its constructor (USA 0x80342398). */
void fn_80342398(int arg0, bool arg1);
}

StageStaffroll::StageStaffroll(int arg0, bool arg1) : StageBase::Base(3) {
    fn_802BEB90();
    fn_80173834(0.0f, 1);
    fn_80342398(arg0, arg1);
}

StageStaffroll::~StageStaffroll() {}

int StageStaffroll::UnkSlot1() {
    if (fn_80342388() != 0) {
        fn_80173878(1.0f, 0, 1);
        if (fn_80044E10() == 1) {
            return 8;
        }
    }
    return 1;
}
