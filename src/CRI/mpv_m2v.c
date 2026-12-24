/* CRI MPV (mpv_m2v.c): the interface to the decoder for MPEG-2, which is not in this library: these
 * functions fail (NULL or -1) or do nothing. */
#include <stddef.h>

#include "CRI/mpv.h"

void MPVM2V_Init(void) {}

void MPVM2V_Finish(void) {}

void *MPVM2V_Create(MPV_OBJ *mpv) {
    return NULL;
}

void MPVM2V_Destroy(MPV_OBJ *mpv) {}

void MPVM2V_SetCond(MPV_OBJ *mpv, Sint32 id, Sint32 val) {}

Sint32 MPVM2V_DecodePicAtr(MPV_OBJ *mpv, SJ sj) {
    return -1;
}

Sint32 MPVM2V_DecodeFrm(MPV_OBJ *mpv, SJ sj, MPV_FRM *frm) {
    return -1;
}
