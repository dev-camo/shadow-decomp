/* CRI LSC (lsc_ini.c): the start and the end of the load scheduler. */
#include <string.h>

#include "CRI/lsc.h"

/* The text is for people who look for the version in the game's image. LSC_Init reads the pointer
 * so that the linker keeps it, here and in the PlayStation 2 release, which is why it is
 * volatile. */
const Char8 *const volatile lsc_build = "\nLSC/GC Ver.2.22 Build:Feb 28 2005 15:48:30\n";

Sint32 lsc_init_cnt = 0;

LSC_OBJ lsc_obj[LSC_OBJ_MAX];

/* Both do nothing, on the PlayStation 2 neither. (PS2 0x152228, 0x152230) */
void lsc_EntrySvrInt(void) {}

void lsc_DeleteSvrInt(void) {}

void LSC_Init(void) {
    LSC_CRS crs;

    lsc_build;
    LSC_LockCrs(&crs);
    if (lsc_init_cnt == 0) {
        memset(lsc_obj, 0, sizeof(lsc_obj));
        lsc_EntrySvrInt();
        LSC_EntryErrFunc(NULL, NULL);
    }
    lsc_init_cnt++;
    LSC_UnlockCrs(&crs);
}

void LSC_Finish(void) {
    LSC lsc;
    LSC_CRS crs;
    Sint32 i;

    LSC_LockCrs(&crs);
    if (--lsc_init_cnt == 0) {
        for (i = 0; i < LSC_OBJ_MAX; i++) {
            lsc = &lsc_obj[i];
            if (lsc->used == TRUE) {
                LSC_Destroy(lsc);
            }
        }
        memset(lsc_obj, 0, sizeof(lsc_obj));
        lsc_DeleteSvrInt();
        LSC_EntryErrFunc(NULL, NULL);
    }
    LSC_UnlockCrs(&crs);
}
