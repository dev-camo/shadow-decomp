/* CRI ADXB AHX functions (adx_bahx.c): the decoder of the AHX voice format is a library of its own
 * that puts its functions into these pointers. This game does not have it, so ADX_BASIC.ahx is
 * always null.
 */
#include <stddef.h>

#include "CRI/adx_b.h"

void (*ahxsetsjifunc)(void *ahx, SJ sji) = NULL;
void (*ahxsetdecsmplfunc)(void *ahx, Sint32 nsmpl) = NULL;
void (*ahxtermsupplyfunc)(void *ahx) = NULL;
void (*ahxexecfunc)(ADXB adxb) = NULL;

/* Input stream joint of the AHX decoder. */
void ADXB_SetAhxInSj(ADXB adxb, SJ sji) {
    if (adxb->ahx != NULL) {
        ahxsetsjifunc(adxb->ahx, sji);
    }
}

/* Per-tick decode limit: forwarded to the AHX decoder and kept in samples and 96-sample units. */
void ADXB_SetAhxDecSmpl(ADXB adxb, Sint32 nsmpl) {
    if (adxb->ahx != NULL) {
        ahxsetdecsmplfunc(adxb->ahx, nsmpl);
    }
    adxb->nsmpl = nsmpl;
    adxb->nsmpl96 = nsmpl / 96;
}

/* One decode step of an AHX stream (through the registered hook). */
void ADXB_ExecOneAhx(ADXB adxb) {
    ahxexecfunc(adxb);
}

/* End of input for an AHX decoder attached to the handle. */
void ADXB_AhxTermSupply(ADXB adxb) {
    if (adxb->ahx != NULL) {
        ahxtermsupplyfunc(adxb->ahx);
    }
}
