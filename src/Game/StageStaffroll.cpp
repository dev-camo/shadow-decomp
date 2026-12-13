/* StageStaffroll (file name inferred from the class name). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/StageManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80044254.h"

extern "C" {
void fn_802BEB90(void);
}

StageStaffroll::StageStaffroll(int arg0, int arg1) : StageBase::Base(3) {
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
