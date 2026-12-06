#ifndef CRI_ADX_H
#define CRI_ADX_H

/* CRI ADX library services shared by the ADX modules: the critical section (adx_crs.c), the
 * GameCube manager (adx_mgc.c), the GameCube file system setup (adx_sugc.c) and error reporting
 * (adx_errs.c).
 */
#include "CRI/cri_xpt.h"
#include "layout_check.h"

/* Thread priorities for ADXM_SetupThrd: the priority a locked caller (and a mwidle thread at its
 * border) runs at, then the priorities of the safe, vsync, fs and mwidle threads. The field at
 * 0x10 is only stored, never read, by the code in this executable. */
typedef struct {
    Sint32 lock;   /* 0x00 */
    Sint32 safe;   /* 0x04 */
    Sint32 vsync;  /* 0x08 */
    Sint32 fs;     /* 0x0C */
    Sint32 x10;    /* 0x10 */
    Sint32 mwidle; /* 0x14 */
} ADXM_TPRM;
CHECK_SIZEOF(ADXM_TPRM, 0x18);

/* Parameters of ADXGC_SetupDvdFs. */
typedef struct {
    Sint32 rdmode; /* 0x00 */
} ADXGC_DVDFS_PRM;
CHECK_SIZEOF(ADXGC_DVDFS_PRM, 0x4);

#ifdef __cplusplus
extern "C" {
#endif

/* adx_crs.c */
void ADXCRS_Init(void);
void ADXCRS_Finish(void);
void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
void ADXCRS_Enter(void);
void ADXCRS_Leave(void);

/* adx_mgc.c */
void ADXM_SetupThrd(ADXM_TPRM *tprm);
void ADXM_ExecMain(void);
void ADXM_WaitVsync(void);

/* adx_sugc.c */
void ADXGC_SetupDvdFs(ADXGC_DVDFS_PRM *prm);

/* adx_errs.c */
void ADXERR_ItoA2(Sint32 a, Sint32 b, Char8 *str, Sint32 len);
void ADXERR_CallErrFunc2(const Char8 *msg1, const Char8 *msg2);
void ADXERR_CallErrFunc1(const Char8 *msg);
void ADXERR_Finish(void);
void ADXERR_Init(void);

#ifdef __cplusplus
}
#endif

#endif
