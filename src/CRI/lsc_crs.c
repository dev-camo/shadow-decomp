/* CRI LSC (lsc_crs.c): the lock of the load scheduler, which is that of the stream joints. */
#include "CRI/lsc.h"

/* crs is for systems on which the lock has a state. */
void LSC_LockCrs(LSC_CRS *crs) {
    SJCRS_Lock();
}

void LSC_UnlockCrs(LSC_CRS *crs) {
    SJCRS_Unlock();
}
