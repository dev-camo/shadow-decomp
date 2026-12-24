/* CRI SJCRS (sj_crs.c): the lock of the stream joints, which turns the interrupts off. The
 * PlayStation 2 release takes the server manager's lock (svm.c) here. */
#include <dolphin/os.h>

#include "CRI/sj.h"

/* volatile: SJCRS_Unlock loads the new level again before it tests it. */
volatile Sint32 sjcrs_lvl = 0;
Sint32 sjcrs_msk = 0; /* whether the interrupts were on before */

/* number of users (name inferred)
 * volatile: SJCRS_Init and SJCRS_Finish load the new count again before they test it, in the
 * PlayStation 2 release (SLUS-21261, 0x155D08 and 0x155D40) as well. */
static volatile Sint32 sj_init_count = 0;

void SJCRS_Init(void) {
    sj_init_count++;
    if (sj_init_count == 1) {
        sjcrs_lvl = 0;
    }
}

void SJCRS_Finish(void) {
    sj_init_count--;
    if (sj_init_count == 0) {
        sjcrs_lvl = 0;
    }
}

void SJCRS_Lock(void) {
    if (sjcrs_lvl == 0) {
        sjcrs_msk = OSDisableInterrupts();
    }
    sjcrs_lvl++;
}

void SJCRS_Unlock(void) {
    sjcrs_lvl--;
    if (sjcrs_lvl == 0) {
        OSRestoreInterrupts(sjcrs_msk);
    }
}
