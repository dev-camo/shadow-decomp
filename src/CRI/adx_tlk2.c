/* CRI ADXT (adx_tlk2.c): starts the playback of a file.
 *
 * The original file also has ADXT_StartFnameRange and the functions that play from memory. This
 * game keeps nothing of them.
 *
 * The name of adxt_StartFname is inferred from that of ADXT_StartFname. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_t.h"

static void adxt_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid);
static void adxt_StartFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct);
static void adxt_StartFname(ADXT adxt, Char8 *fname);

void ADXT_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid) {
    ADXCRS_Enter();
    adxt_StartAfs(adxt, patid, fid);
    ADXCRS_Leave();
}

/* Plays file fid of the archive that is loaded as partition patid. The next call of the server
 * opens the file (adxt_stat_decinfo). (PS2 0x147D40) */
static void adxt_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid) {
    Char8 msg[16];
    Sint32 ofst;
    Sint32 nsct;
    void *dir;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080811 adxt_StartAfs: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    if (ADXF_GetFnameRangeEx(patid, fid, adxt->fnamebuf, &dir, &ofst, &nsct) != 0) {
        return;
    }
    if (adxt->stm == NULL) {
        ADXERR_ItoA2(patid, fid, msg, 16);
        ADXERR_CallErrFunc2("E8101202 adxt_StartAfs: can't open ", msg);
        adxt->ercode = ADXT_ERR_SHRTBUF;
        adxt->stat = ADXT_STAT_ERROR;
        return;
    }
    adxt->stm_fname = adxt->fnamebuf;
    adxt->stm_dir = dir;
    adxt->stm_ofst = ofst;
    adxt->stm_nsct = nsct;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->stmstart = 1;
    adxt->pmode = ADXT_PMODE_AFS;
    ADXT_SetLnkSw(adxt, 0);
}

/* Plays range_sct sectors of a file from sector ofst_sct on. (PS2 0x147E98) */
static void adxt_StartFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct) {
    if (adxt == NULL || fname == NULL) {
        ADXERR_CallErrFunc1("E02080807 adxt_StartFnameRange: parameter error");
        return;
    }
    ADXT_Stop(adxt);
    strcpy(adxt->fnamebuf, fname);
    adxt->stm_fname = adxt->fnamebuf;
    adxt->stm_dir = NULL;
    adxt->stm_ofst = ofst_sct;
    adxt->stm_nsct = range_sct;
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->stmstart = 1;
    adxt->pmode = ADXT_PMODE_FNAME;
    ADXT_SetLnkSw(adxt, 0);
}

void ADXT_StartFname(ADXT adxt, Char8 *fname) {
    ADXCRS_Enter();
    adxt_StartFname(adxt, fname);
    ADXCRS_Leave();
}

/* (PS2 0x147F90) */
static void adxt_StartFname(ADXT adxt, Char8 *fname) {
    adxt_StartFnameRange(adxt, fname, 0, ADXSTM_NSCT_INF);
}
