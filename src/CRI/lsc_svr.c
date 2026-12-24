/* CRI LSC (lsc_svr.c): the server of the load scheduler. */
#include <string.h>

#include "CRI/lsc.h"

/* Has the stream controller load the next file. The caller of LSC_EntryFileRange keeps the name:
 * when it is another one by now, the file is not loaded, and the message comes again with each
 * call. */
void lsc_StatWait(LSC lsc) {
    LSC_SINFO *sinfo;
    Char8 *fname;
    Uint32 len;
    Uint32 sum;
    Uint32 i;

    sinfo = &lsc->sinfo[lsc->rpos];
    if (lsc->nstm > 0) {
        ADXSTM_StopNw(lsc->fp);
        ADXSTM_ReleaseFileNw(lsc->fp);
        fname = sinfo->fname;
        len = strlen(fname);
        sum = 0;
        for (i = 0; i < len; i++) {
            sum += (Uint8)fname[i];
        }
        if (sum != sinfo->fname_sum) {
            LSC_CallErrFunc("E0013: '%s' is different from entry file name.(LSC_ExecServer)\n",
                            sinfo->fname);
            return;
        }
        ADXSTM_BindFileNw(lsc->fp, sinfo->fname, sinfo->dir, sinfo->ofst, sinfo->fsct);
        ADXSTM_SetEos(lsc->fp, sinfo->fsct);
        lsc->fsct = sinfo->fsct;
        sinfo->rdsct = 0;
        lsc->rdflg = 0;
        /* (sic) always true */
        if (lsc->rdflg == 0) {
            ADXSTM_SetBufSize(lsc->fp, lsc->bufmin, lsc->bsize);
            ADXSTM_Seek(lsc->fp, 0);
            ADXSTM_Start(lsc->fp);
            lsc->rdflg = 1;
        }
        sinfo->stat = LSC_STM_STAT_READ;
    }
}

void lsc_StatRead(LSC lsc) {
    LSC_SINFO *sinfo;

    if (lsc->fp == NULL) {
        LSC_CallErrFunc("E0007: lsc->fp=NULL\n");
        return;
    }
    sinfo = &lsc->sinfo[lsc->rpos];
    switch (ADXSTM_GetStat(lsc->fp)) {
    case ADXSTM_STAT_ERROR:
        lsc->stat = LSC_STAT_ERR;
        break;
    case ADXSTM_STAT_EXEC:
        sinfo->rdsct = ADXSTM_Tell(lsc->fp);
        break;
    case ADXSTM_STAT_END:
        sinfo->rdsct = lsc->fsct;
        sinfo->stat = LSC_STM_STAT_END;
        break;
    }
}

/* Takes the loaded file off the list, or puts it at the end again (LSC_SetLpFlg). */
void lsc_StatEnd(LSC lsc) {
    Char8 *fname;
    void *dir;
    Sint32 ofst;
    Sint32 nsct;
    LSC_SINFO *sinfo;

    fname = NULL;
    dir = NULL;
    ofst = 0;
    nsct = 0;
    if (lsc->fp != NULL) {
        if (lsc->lpflg == 1) {
            sinfo = &lsc->sinfo[lsc->rpos];
            fname = sinfo->fname;
            dir = sinfo->dir;
            ofst = sinfo->ofst;
            nsct = sinfo->fsct;
        }
        lsc->nstm--;
        lsc->rpos = (lsc->rpos + 1) % LSC_STM_MAX;
        if (lsc->nstm <= 0) {
            LSC_CallStatFunc();
            lsc->stat = LSC_STAT_WAIT;
        }
        if (lsc->lpflg == 1) {
            LSC_EntryFileRange(lsc, fname, dir, ofst, nsct);
        }
    }
}

void lsc_ExecHndl(LSC lsc) {
    if (lsc->pause == TRUE) {
        return;
    }
    if (lsc->stat != LSC_STAT_EXEC) {
        return;
    }
    if (lsc->nstm <= 0) {
        return;
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_READ) {
        lsc_StatRead(lsc);
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_END) {
        lsc_StatEnd(lsc);
    }
    if (lsc->sinfo[lsc->rpos].stat == LSC_STM_STAT_WAIT) {
        lsc_StatWait(lsc);
    }
}
