/* CRI MPS (mps_get.c): returns the values of the last headers. */
#include <stddef.h>

#include "CRI/mps.h"

/* Nothing to initialise. */
void MPSGET_Init(void) {}

/* Nothing to release. */
void MPSGET_Finish(void) {}

/* Copy of the last pack header (SCR, mux_rate; -1 when not seen). */
Sint32 MPS_GetPackHd(MPS mps, MPS_PACKHD *hd) {
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020201);
    }
    *hd = mps->packhd;
    return 0;
}

/* Copy of system header `no` (0..2; -1 fields when not seen). */
Sint32 MPS_GetSysHd(MPS mps, MPS_SYSHD *hd, Sint32 no) {
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020202);
    }
    *hd = mps->syshd[no];
    return 0;
}

/* Copy of the most recent system header. */
Sint32 MPS_GetLastSysHd(MPS mps, MPS_SYSHD *hd) {
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020202);
    }
    *hd = mps->last_syshd;
    return 0;
}

/* Copy of the last packet header (stream id, type, PTS/DTS, payload length and offset). */
Sint32 MPS_GetPketHd(MPS mps, MPS_PKETHD *hd) {
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020203);
    }
    *hd = mps->pkethd;
    return 0;
}
