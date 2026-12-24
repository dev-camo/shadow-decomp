/* CRI ADX for the GameCube (adx_sugc.c, ADXGCSDK Ver.20Apr2004Patch2): sets up the file system for
 * the ADX library. */
#include <stddef.h>

#include "CRI/adx.h"
#include "CRI/cvfs.h"

/* volatile: ADXGC_SetupDvdFs reads this pointer without using it, as the start functions of the
 * library's other parts do with theirs (cri_cvfs.c, lsc_ini.c). */
const Char8 *const volatile adxgcsdk_build =
    "\nADXGCSDK Ver.20Apr2004Patch2 Build:Feb 28 2005 15:49:05\n";

void adxgc_err_dvd(void *obj, const Char8 *msg, void *hn) {
    ADXERR_CallErrFunc1(msg);
}

/* The devices are "MFS" for files in memory (mfci.c) and "GCD" for the disc (gcci.c). prm can be
 * NULL. */
void ADXGC_SetupDvdFs(ADXGC_DVDFS_PRM *prm) {
    adxgcsdk_build;
    cvFsEntryErrFunc(adxgc_err_dvd, NULL);
    cvFsAddDev("MFS", mfCiGetInterface, NULL);
    cvFsEntryErrFunc(adxgc_err_dvd, NULL);
    cvFsAddDev("GCD", gcCiGetInterface, NULL);
    cvFsSetDefDev("GCD");
    if (prm != NULL) {
        gcCiSetRdMode(NULL, 0, 0, prm->rdmode);
    } else {
        gcCiSetRdMode(NULL, 0, 0, 0);
    }
}
