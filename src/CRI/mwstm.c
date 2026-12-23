/* CRI Sofdec MW player stream-controller glue (mwstm.c): MWSTM_* wrappers over the ADX stream
 * controller (ADXSTM) that pulls the movie file from the DVD into the player's file ring buffer.
 *
 * Source from the RE4 GameCube decompilation, unchanged.
 */
#include "CRI/mwstm.h"

/* ADXSTM_STAT_* of the controller. */
Sint32 MWSTM_GetStat(ADXSTM stm) {
    return ADXSTM_GetStat(stm);
}

/* Non-blocking stop and unbind. */
void MWSTM_ReqStop(ADXSTM stm) {
    ADXSTM_StopNw(stm);
    ADXSTM_ReleaseFileNw(stm);
}

/* Starts streaming the bound range; the player treats a result of -1 as a refusal. */
Sint32 MWSTM_ReqStart(ADXSTM stm) {
    return ADXSTM_Start(stm);
}

/* Unbinds, binds the new file range (no-wait) and sets the end-of-stream at its length. */
void MWSTM_SetFileRange(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    ADXSTM_ReleaseFileNw(stm);
    ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
    ADXSTM_SetEos(stm, nsct);
}

/* Destroys the controller. */
void MWSTM_Destroy(ADXSTM stm) {
    ADXSTM_Destroy(stm);
}

/* Creates a real-time controller writing into `sj`. */
ADXSTM MWSTM_Create(SJ sj) {
    return ADXSTM_Create(sj, 0);
}

/* Refill policy in bytes (min = refill when below, max = request size); the parameters keep the
 * sector names of the header although ADXSTM_SetBufSize takes byte counts. */
void MWSTM_SetFlowLimit(ADXSTM stm, Sint32 min_nsct, Sint32 max_nsct) {
    if (stm != 0) {
        ADXSTM_SetBufSize(stm, min_nsct, max_nsct);
    }
}

/* Whether the controller is in ADXSTM_STAT_ERROR. */
Bool MWSTM_IsFsStatErr(ADXSTM stm) {
    return ADXSTM_GetStat(stm) == ADXSTM_STAT_ERROR;
}

/* Nothing to finish on this platform; the MW player's library finish calls it. The name is from an
 * unstripped PS2 binary of Sonic Heroes. */
Sint32 MWSTM_FinishStatic(void) {
    return 0;
}

/* Nothing to initialise on this platform (0); the MW player's library init reports a failure
 * when it returns non-zero. */
Sint32 MWSTM_InitStatic(void) {
    return 0;
}
