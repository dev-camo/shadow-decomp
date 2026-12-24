/* CRI Sofdec MW player (mwstm.c): the access to the stream controller (adx_stmc.c), which loads the
 * movie. */
#include <stddef.h>

#include "CRI/mwstm.h"

/* 0: no error */
Sint32 MWSTM_InitStatic(void) {
    return 0;
}

Sint32 MWSTM_FinishStatic(void) {
    return 0;
}

Bool MWSTM_IsFsStatErr(ADXSTM stm) {
    return ADXSTM_GetStat(stm) == ADXSTM_STAT_ERROR;
}

/* In bytes. */
void MWSTM_SetFlowLimit(ADXSTM stm, Sint32 min, Sint32 max) {
    if (stm != NULL) {
        ADXSTM_SetBufSize(stm, min, max);
    }
}

ADXSTM MWSTM_Create(SJ sj) {
    return ADXSTM_Create(sj, 0);
}

void MWSTM_Destroy(ADXSTM stm) {
    ADXSTM_Destroy(stm);
}

void MWSTM_SetFileRange(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    ADXSTM_ReleaseFileNw(stm);
    ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
    ADXSTM_SetEos(stm, nsct);
}

/* The player takes -1 as an error, which does not occur here. */
Sint32 MWSTM_ReqStart(ADXSTM stm) {
    return ADXSTM_Start(stm);
}

void MWSTM_ReqStop(ADXSTM stm) {
    ADXSTM_StopNw(stm);
    ADXSTM_ReleaseFileNw(stm);
}

/* ADXSTM_STAT_* */
Sint32 MWSTM_GetStat(ADXSTM stm) {
    return ADXSTM_GetStat(stm);
}
