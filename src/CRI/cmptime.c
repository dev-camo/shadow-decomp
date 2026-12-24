/* CRI UTY (cmptime.c): compares two times that are given as a count and a scale. */
#include "CRI/cri_xpt.h"
#include "CRI/uty.h"

/* TRUE when time cnt1/tscl1 <= cnt2/tscl2 (cross-multiplied in 64 bits). */
Bool UTY_CmpTime(Sint32 cnt1, Sint32 tscl1, Sint32 cnt2, Sint32 tscl2) {
    Bool ret;
    Sint32 sz = sizeof(Sint64);

    /* CRI's 64-bit type check is compiled in: it spins forever without a 64-bit type. */
    if (sz < 8) {
        for (;;) {
        }
    }
    if ((Sint64)cnt1 * tscl2 <= (Sint64)cnt2 * tscl1) {
        ret = TRUE;
    } else {
        ret = FALSE;
    }
    return ret;
}
