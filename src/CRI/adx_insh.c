/* CRI ADXT (adx_insh.c): puts a header in front of sound data that has none. */
#include <string.h>

#include "CRI/sj.h"
#include "CRI/adx_sje.h"
#include "CRI/adx_t.h"

Sint8 adxt_hdbuf[0x400];
Sint8 adxt_dmybuf[0x40];

/* Has the encoder (adx_sje.c) make the header, for which it gets no samples, and puts it into the
 * decoder's input. Never returns when the encoder makes none or the input has no room. */
void ADXT_InsertHdrSfa(ADXT adxt, Sint32 nch, Sint32 sfreq, Sint32 nsmpl) {
    SJ sjs[2];
    SJCK ck;
    SJCK ck2;
    SJ sjo;
    SJ sji;
    ADXSJE sje;

    ADXSJE_Init();
    sjo = SJRBF_Create(adxt_hdbuf, sizeof(adxt_hdbuf), 0);
    sjs[0] = SJMEM_Create(&adxt_dmybuf[0], sizeof(adxt_dmybuf) / 2);
    sjs[1] = SJMEM_Create(&adxt_dmybuf[sizeof(adxt_dmybuf) / 2], sizeof(adxt_dmybuf) / 2);
    sji = adxt->sji;
    sje = ADXSJE_Create(2, sjs, sjo);
    ADXSJE_SetConfigSfa(sje, nch, sfreq, nsmpl);
    ADXSJE_Start(sje);
    ADXSJE_ExecServer();
    SJ_GetChunk(sjo, SJ_LIN_DATA, sizeof(adxt_hdbuf), &ck);
    if (ck.len == 0) {
        for (;;) {
        }
    }
    SJ_GetChunk(sji, SJ_LIN_FREE, ck.len, &ck2);
    if (ck2.len < ck.len) {
        for (;;) {
        }
    }
    memcpy(ck2.data, ck.data, ck.len);
    SJ_PutChunk(sjo, SJ_LIN_FREE, &ck);
    SJ_PutChunk(sji, SJ_LIN_DATA, &ck2);
    ADXSJE_Stop(sje);
    ADXSJE_Destroy(sje);
    SJ_Destroy(sjo);
    SJ_Destroy(sjs[1]);
    SJ_Destroy(sjs[0]);
    ADXSJE_Finish();
}
