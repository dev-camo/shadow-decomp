/* CRI ADXCRS (adx_crs.c): the lock of the ADX library. It is the server manager's lock (svm.c). */
#include "CRI/adx.h"
#include "CRI/svm.h"

Sint32 adxcrs_lvl = 0; /* set back by the first and the last user, not used otherwise */

/* number of users (name inferred)
 * volatile: ADXCRS_Init and ADXCRS_Finish load the new count again before they test it, in the
 * PlayStation 2 release (SLUS-21261, 0x136B68 and 0x136B98) as well. */
volatile Sint32 adxcrs_cnt = 0;

void ADXCRS_Init(void) {
    adxcrs_cnt++;
    if (adxcrs_cnt == 1) {
        adxcrs_lvl = 0;
    }
}

void ADXCRS_Finish(void) {
    adxcrs_cnt--;
    if (adxcrs_cnt == 0) {
        adxcrs_lvl = 0;
    }
}

void ADXCRS_Lock(void) {
    SVM_Lock();
}

void ADXCRS_Unlock(void) {
    SVM_Unlock();
}

/* The public functions call these two at their start and at their end. They do nothing in this
 * version. */
void ADXCRS_Enter(void) {}

void ADXCRS_Leave(void) {}
