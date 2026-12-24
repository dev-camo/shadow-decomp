#ifndef CRI_MWSTM_H
#define CRI_MWSTM_H

/* CRI Sofdec: the player's access to the stream controller (mwstm.c). */
#include "CRI/adx_stm.h"

#ifdef __cplusplus
extern "C" {
#endif

Sint32 MWSTM_InitStatic(void);
Sint32 MWSTM_FinishStatic(void);
Bool MWSTM_IsFsStatErr(ADXSTM stm);
void MWSTM_SetFlowLimit(ADXSTM stm, Sint32 min, Sint32 max);
ADXSTM MWSTM_Create(SJ sj);
void MWSTM_Destroy(ADXSTM stm);
void MWSTM_SetFileRange(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
Sint32 MWSTM_ReqStart(ADXSTM stm);
void MWSTM_ReqStop(ADXSTM stm);
Sint32 MWSTM_GetStat(ADXSTM stm);

#ifdef __cplusplus
}
#endif

#endif
