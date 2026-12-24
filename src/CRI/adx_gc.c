/* CRI ADXT (adx_gc.c): function of the GameCube version. */
#include "CRI/adx_rna.h"
#include "CRI/adx_t.h"

/* Whether the sound output corrects the rate of the samples (ADXRNA_SetAdjsfreqFlg). */
void ADXGC_SetAdjsfreqFlg(ADXT adxt, Sint32 flg) {
    ADXRNA_SetAdjsfreqFlg(adxt->rna, flg);
}
