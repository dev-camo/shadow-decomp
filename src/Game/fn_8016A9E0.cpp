/* Stage callbacks referenced by lbl_804C4A18 (Game/fn_80176BE4.cpp). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/PJSLauncher.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkObject_800B74B4.h"

extern "C" {

bool fn_8016AA88(void) {
    return true;
}

bool fn_8016AA80(void) {
    return true;
}

bool fn_8016AA78(void) {
    return true;
}

bool fn_8016AA70(void) {
    return true;
}

/* Precondition: fn_80078C88() must return a non-null manager. */
bool fn_8016AA30(void) {
    fn_80078C88()->AddRef(14);
    fn_801D2DE8(2);
    fn_80078C88()->AddRef(13);
    return true;
}

bool fn_8016AA28(void) {
    return true;
}

bool fn_8016AA20(void) {
    return true;
}

/* Precondition: fn_80078C88() must return a non-null manager. */
bool fn_8016A9E0(void) {
    fn_80078C88()->Release(14);
    fn_801D2D14(2);
    fn_80078C88()->Release(13);
    return true;
}

} // extern "C"
