/* CRI GCCI (gcci_sub.c): settings of gcci.c: whether it reads in the background (0:
 * DVDReadAsyncPrio, otherwise DVDReadPrio), and the folder that is put in front of all file names.
 */
#include "CRI/cri_xpt.h"
#include "CRI/cvfs.h"

GCCI_RDMODE gcg_ci_rdmode = {0};
Char8 gcg_ci_root_dir[256];

/* Sets gcg_ci_rdmode; ADXGC_SetupDvdFs passes its parameters' read mode, or 0 when called
 * without parameters (as this game calls it). */
void gcCiSetRdMode(void *obj, Sint32 a, Sint32 b, Sint32 mode) {
    gcg_ci_rdmode.mode = mode;
}
