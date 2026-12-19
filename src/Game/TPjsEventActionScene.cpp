/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading, and
 * the event's shared state. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkManager_80170D8C.h"
#include <cstring>

/* Set while the event's frame value is being reset (meaning unknown; placeholder name). */
static u8 lbl_805EF2B4;

/* The object fn_801723E0 returns and the pointer it caches. */
static UnkObject_801723E0 lbl_80580208;
static UnkObject_801723E0 *lbl_805EF294;

UnkObject_801723E0 *fn_801723E0(void) {
    if (lbl_805EF294 == 0) {
        lbl_805EF294 = &lbl_80580208;
    }
    return lbl_805EF294;
}

/* The manager passed in is not read. */
void fn_80172EE8(TPjsEventActionManager *manager) {
    lbl_805EF2A0 = -1;
    lbl_805EF2A4 = -1;
    lbl_805EF2A8 = 0.0f;
    memset(lbl_805EF2AC, 0, sizeof(lbl_805EF2AC));
    memset(&lbl_80580218, 0, sizeof(lbl_80580218));
    lbl_805EF2B4 = 0;
}
