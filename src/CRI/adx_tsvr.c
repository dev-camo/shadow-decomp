/* CRI ADXT (adx_tsvr.c): the states of a playback, which ADXT_ExecServer runs (ADXT_ExecHndl), and
 * the functions that the decoder and the stream call at the end of a loop or a file. The functions
 * of the single states are expanded in adxt_ExecHndl. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_b.h"
#include "CRI/adx_dcd.h"
#include "CRI/adx_t.h"

/* called when the header is read */
static ADXT_ENDDECINFO_FUNC adxt_enddecinfo_cbfn = NULL;

/* values of the last calls for the debugger */
Sint32 adxt_dbg_nch;
Sint32 adxt_dbg_ndt;
Sint32 adxt_dbg_rna_ndata;

/* At the start of a loop: keeps the state of the decoder, which then calls adxt_trap_entry at the
 * end of the loop. */
void adxt_trap_entry_lps(void *obj) {
    ADXT adxt;
    ADXSJD sjd;
    Sint32 lspos;
    Sint32 lsofst;
    Sint32 lepos;

    adxt = obj;
    sjd = adxt->sjd;
    lspos = ADXSJD_GetLpStartPos(sjd);
    lsofst = ADXSJD_GetLpStartOfst(sjd);
    lepos = ADXSJD_GetLpEndPos(sjd);
    ADXSJD_TakeSnapshot(sjd);
    ADXSJD_SetTrapCnt(sjd, 0);
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl = lepos - lspos);
    ADXSJD_SetTrapDtLen(sjd, lsofst);
    ADXSJD_SetDecPos(sjd, lspos);
    ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry, adxt);
}

/* At the end of a loop: drops the rest of its last sector and takes the decoder back to the
 * start. */
void adxt_trap_entry(void *obj) {
    ADXT adxt;
    ADXSJD sjd;
    SJ sji;
    Sint32 lspos;
    Sint32 lsofst;
    Sint32 lepos;
    SJCK ck;

    adxt = obj;
    sjd = adxt->sjd;
    sji = adxt->sji;
    lspos = ADXSJD_GetLpStartPos(sjd);
    lsofst = ADXSJD_GetLpStartOfst(sjd);
    lepos = ADXSJD_GetLpEndPos(sjd);
    if ((adxt->pmode == ADXT_PMODE_MEM || adxt->pmode == ADXT_PMODE_SJ) && adxt->lpflg == 0) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        return;
    }
    SJ_GetChunk(sji, SJ_LIN_DATA, adxt->lp_skiplen, &ck);
    if (ck.len < adxt->lp_skiplen) {
        ADXERR_CallErrFunc1("E8101201 adxt_trap_entry: not enough data");
    }
    SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
    ADXSJD_SetTrapCnt(sjd, 0);
    ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl = lepos - lspos);
    ADXSJD_SetTrapDtLen(sjd, lsofst);
    ADXSJD_SetDecPos(sjd, lspos);
    if (adxt->pmode == ADXT_PMODE_MEM) {
        SJ_Reset(sji);
        SJ_GetChunk(sji, SJ_LIN_DATA, lsofst, &ck);
        SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
    }
    ADXSJD_RestoreSnapshot(sjd);
    adxt->lpcnt++;
}

/* When the sector with the end of a loop is read: goes on at the sector with its start. If the loop
 * is off by now, the rest of the file is read, and the decoder does not jump back either. */
void adxt_eos_entry(void *obj) {
    ADXT adxt;
    ADXSTM stm;
    ADXSJD sjd;
    Sint32 lsofst;

    adxt = obj;
    stm = adxt->stm;
    sjd = adxt->sjd;
    if (stm == NULL || sjd == NULL) {
        return;
    }
    lsofst = ADXSJD_GetLpStartOfst(sjd);
    if (adxt->lpflg == 0) {
        if (ADXSJD_GetDecDtLen(adxt->sjd) >= adxt->lpoffpos) {
            ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
        }
        ADXSTM_SetEos(adxt->stm, ADXSTM_EOS_INF);
    } else {
        ADXSTM_Seek(stm, lsofst / ADXT_SCT_SIZE);
    }
}

/* Passes the panning of the channels on to the sound output. */
void adxt_set_outpan(ADXT adxt) {
    if (ADXSJD_GetNumChan(adxt->sjd) == 1) {
        ADXT_SetOutPan(adxt, 0, adxt->outpan[0]);
    } else {
        ADXT_SetOutPan(adxt, 0, adxt->outpan[0]);
        ADXT_SetOutPan(adxt, 1, adxt->outpan[1]);
    }
}

/* At the end of a file when the data consists of several: looks for the header of the next one and
 * starts the decoder there. The data may be in two parts, and the header in either; without a
 * header nothing follows. */
void adxt_nlp_trap_entry(void *obj) {
    ADXT adxt;
    ADXSJD sjd;
    SJ sji;
    SJCK ck;
    SJCK ck2;
    SJCK ck3;
    SJCK ck4;
    Sint16 dlen;
    Sint16 dlen2;
    Sint32 pos;
    Sint32 ret;
    Sint32 ret2;
    Sint32 pos2;

    adxt = obj;
    sjd = adxt->sjd;
    sji = adxt->sji;
    if (adxt->lnkflg == 0) {
        return;
    }
    dlen2 = 0;
    SJ_GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
    SJ_GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &ck3);
    if (ADX_DecodeFooter(ck.data, ck.len, &dlen) != 0) {
        ADXT_SetLnkSw(adxt, 0);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck3);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
        return;
    }
    pos = dlen;
    pos2 = 0;
    ret = ADX_ScanInfoCode(ck.data + pos, ck.len - pos, &dlen);
    if (ret == 0) {
        ret2 = -1;
    } else {
        ret2 = ADX_ScanInfoCode(ck3.data, ck3.len, &dlen2);
    }
    pos += dlen;
    pos2 += dlen2;
    if (ret != 0 && ret2 != 0) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck3);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
        ADXT_SetLnkSw(adxt, 0);
        return;
    }
    if (ret == 0) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck3);
        SJ_SplitChunk(&ck, pos, &ck, &ck2);
        SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck2);
    } else {
        SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
        SJ_SplitChunk(&ck3, pos2, &ck3, &ck4);
        SJ_PutChunk(sji, SJ_LIN_FREE, &ck3);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck4);
    }
    adxt->decofst += ADXSJD_GetDecNumSmpl(sjd);
    ADXSJD_Stop(sjd);
    ADXSJD_Start(sjd);
    ADXSJD_ExecHndl(sjd);
    if (ADXSJD_GetStat(sjd) != ADXSJD_STAT_DECODE) {
        ADXT_SetLnkSw(adxt, 0);
        return;
    }
    ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
    ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
    ADXSJD_SetTrapDtLen(sjd, 0);
    ADXSJD_SetTrapCnt(sjd, 0);
}

/* ADXT_STAT_DECINFO: starts the stream once it is idle, then waits until the decoder has read the
 * header. Sets the number of samples for each call of the server, what happens at the end of the
 * loop or the file, and the sound output. (PS2 0x148940) */
void adxt_stat_decinfo(ADXT adxt) {
    ADXSJD sjd;
    Sint32 sfreq;
    Sint32 nloop;
    Sint32 blksmpl;
    Sint32 nch;
    Sint32 tnsmpl;
    Sint32 bps;
    void *info;
    Sint32 leofst;
    Sint32 lepos;
    Sint32 stat;
    Char8 msg[32];
    Sint32 transps;
    Sint32 detune;

    sjd = adxt->sjd;
    transps = 0;
    detune = 0;
    if ((adxt->pmode == ADXT_PMODE_FNAME || adxt->pmode == ADXT_PMODE_AFS) && adxt->stmstart == 1) {
        if (ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_EXEC) {
            return;
        }
        if (adxt->sjf != NULL) {
            SJ_Reset(adxt->sjf);
        }
        adxt_start_stm(adxt, adxt->stm_fname, adxt->stm_dir, adxt->stm_ofst, adxt->stm_nsct);
        adxt->stmstart = 0;
    }
    stat = ADXSJD_GetStat(sjd);
    if (stat == ADXSJD_STAT_DECODE) {
        nch = ADXSJD_GetNumChan(sjd);
        if (nch > adxt->maxnch) {
            ADXERR_ItoA2(nch, adxt->maxnch, msg, 16);
            ADXERR_CallErrFunc2("E9081001 adxt_stat_decinfo: can't play this number of channels",
                                msg);
            ADXT_Stop(adxt);
            return;
        }
        sfreq = ADXSJD_GetSfreq(sjd);
        nloop = ADXSJD_GetNumLoop(sjd);
        if (nloop > 0) {
            adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3;
        } else {
            adxt->maxdecsmpl = sfreq / adxt->svrfreq * 3 / 2;
        }
        blksmpl = ADXSJD_GetBlkSmpl(sjd) * 2;
        adxt->maxdecsmpl = (adxt->maxdecsmpl + blksmpl) / blksmpl * blksmpl;
        ADXSJD_SetMaxDecSmpl(sjd, adxt->maxdecsmpl);
        if (nloop > 0) {
            if (adxt->pmode == ADXT_PMODE_MEM) {
                adxt->lp_skiplen = 0;
            } else {
                leofst = ADXSJD_GetLpEndOfst(sjd);
                adxt->lp_skiplen = ADXT_SCT_SIZE - leofst % ADXT_SCT_SIZE;
                leofst = (leofst + ADXT_SCT_SIZE - 1) / ADXT_SCT_SIZE;
                adxt->lp_skiplen = adxt->lp_skiplen % ADXT_SCT_SIZE;
                adxt->lesct = leofst;
                ADXSTM_SetEos(adxt->stm, leofst);
                ADXSTM_EntryEosFunc(adxt->stm, adxt_eos_entry, adxt);
            }
            lepos = ADXSJD_GetLpEndPos(sjd);
            adxt->trpnsmpl = ADXSJD_GetLpStartPos(sjd);
            ADXSJD_SetTrapNumSmpl(sjd, adxt->trpnsmpl);
            ADXSJD_SetTrapDtLen(sjd, 0);
            ADXSJD_SetTrapCnt(sjd, 0);
            ADXSJD_EntryTrapFunc(sjd, adxt_trap_entry_lps, adxt);
        } else {
            if (adxt->stm != NULL) {
                ADXSTM_SetEos(adxt->stm, ADXSTM_EOS_INF);
            }
            ADXSJD_SetTrapNumSmpl(sjd, ADXSJD_GetTotalNumSmpl(sjd));
            ADXSJD_SetTrapDtLen(sjd, 0);
            ADXSJD_SetTrapCnt(sjd, 0);
            ADXSJD_EntryTrapFunc(sjd, adxt_nlp_trap_entry, adxt);
        }
        sfreq = ADXSJD_GetSfreq(sjd);
        nch = ADXSJD_GetNumChan(sjd);
        tnsmpl = ADXSJD_GetTotalNumSmpl(sjd);
        bps = ADXSJD_GetOutBps(sjd);
        ADXRNA_SetBitPerSmpl(adxt->rna, bps);
        ADXRNA_SetSfreq(adxt->rna, sfreq);
        ADXRNA_SetNumChan(adxt->rna, nch);
        ADXRNA_SetTotalNumSmpl(adxt->rna, tnsmpl);
        ADXT_SetOutVol(adxt, adxt->outvol);
        ADXT_GetTranspose(adxt, &transps, &detune);
        if (transps != 0 || detune != 0) {
            ADXT_SetTranspose(adxt, transps, detune);
        }
        adxt_set_outpan(adxt);
        if (adxt->amp != NULL) {
            ADXAMP_SetSfreq(adxt->amp, sfreq);
        }
        if (ADXSJD_GetFormat(sjd) == ADXB_TYPE_SPSD) {
            info = ADXSJD_GetSpsdInfo(sjd);
            ADXRNA_SetStmHdInfo(adxt->rna, info);
        }
        ADXRNA_SetTransSw(adxt->rna, 1);
        if (adxt_enddecinfo_cbfn != NULL) {
            adxt_enddecinfo_cbfn(adxt, sfreq, nch, tnsmpl);
        }
        adxt->stat = ADXT_STAT_PREP;
    } else if (stat == ADXSJD_STAT_ERROR) {
        adxt->stat = ADXT_STAT_ERROR;
    }
}

/* Returns the function that was set before. The name is inferred. (PS2 0x148D50) */
ADXT_ENDDECINFO_FUNC ADXT_SetCbEndDecInfo(ADXT_ENDDECINFO_FUNC func) {
    ADXT_ENDDECINFO_FUNC old;

    old = adxt_enddecinfo_cbfn;
    adxt_enddecinfo_cbfn = func;
    return old;
}

/* ADXT_STAT_PREP: starts the output when it has enough samples, when it has no room for another
 * block or when the decoder has read everything. In the last case each channel gets silence behind
 * the end. (PS2 0x148D68) */
void adxt_stat_prep(ADXT adxt) {
    ADXRNA rna;
    ADXSJD sjd;
    Sint32 npoolsmpl;
    Sint32 nroomsmpl;
    Sint32 startnsmpl;
    Sint32 nch;
    Sint32 i;
    Sint32 nbyte;
    SJ sj;
    SJCK ck;

    rna = adxt->rna;
    sjd = adxt->sjd;
    npoolsmpl = ADXRNA_GetNumData(rna);
    nroomsmpl = ADXRNA_GetNumRoom(rna);
    /* what the decoder makes in two calls is enough, or 0x4000 samples if that is less */
    startnsmpl = adxt->maxdecsmpl * 2;
    startnsmpl = (startnsmpl < 0x4000) ? startnsmpl : 0x4000;
    if (npoolsmpl >= startnsmpl || nroomsmpl <= ADXSJD_GetBlkSmpl(sjd) ||
        ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_END) {
        if (adxt->pstwait_flag == 0) {
            if (adxt->pause_flag == 0) {
                ADXRNA_SetPlaySw(rna, 1);
                adxt->tvofst = 0;
                adxt->svcnt = adxt_vsync_cnt;
            }
            adxt->stat = ADXT_STAT_PLAYING;
        }
        adxt->pstready_flag = 1;
    }
    if (ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_END) {
        nch = ADXT_GetNumChan(adxt);
        nbyte = adxt->maxdecsmpl * nch * 2;
        for (i = 0; i < nch; i++) {
            sj = adxt->sjo[i];
            SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
            memset(ck.data, 0, ck.len);
            SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
        }
    }
}

/* ADXT_STAT_PLAYING: when the decoder has read everything, waits until each channel has less than
 * 64 bytes left for the output. (PS2 0x148EF0) */
void adxt_stat_playing(ADXT adxt) {
    Sint32 nch;
    Sint32 i;

    if (adxt->lpflg == 0 && ADXSJD_GetDecDtLen(adxt->sjd) >= adxt->lpoffpos) {
        ADXSJD_SetTrapNumSmpl(adxt->sjd, -1);
    }
    if (ADXSJD_GetStat(adxt->sjd) == ADXSJD_STAT_END) {
        nch = ADXSJD_GetNumChan(adxt->sjd);
        adxt_dbg_nch = nch;
        for (i = 0; i < nch; i++) {
            adxt_dbg_ndt = SJ_GetNumData(adxt->sjo[i], SJ_LIN_DATA);
            if (adxt_dbg_ndt >= 0x40) {
                break;
            }
        }
        if (i == nch) {
            ADXRNA_SetTransSw(adxt->rna, 0);
            adxt->stat = ADXT_STAT_DECEND;
        }
    }
}

/* ADXT_STAT_DECEND: waits until the output has played what it has. On the PlayStation 2 it also
 * gets silence here. (PS2 0x148FD8) */
void adxt_stat_decend(ADXT adxt) {
    adxt_dbg_rna_ndata = ADXRNA_GetNumData(adxt->rna);
    if (ADXRNA_GetNumData(adxt->rna) <= 0) {
        ADXRNA_SetPlaySw(adxt->rna, 0);
        adxt->stat = ADXT_STAT_PLAYEND;
    }
}

/* ADXT_STAT_PLAYEND: nothing is left to do. (PS2 0x1491E0) */
void adxt_stat_playend(ADXT adxt) {}

/* When a file could not be read, the playback has failed. (PS2 0x149528) */
void ADXT_ExecRdErrChk(ADXT adxt) {
    if (adxt->stm != NULL && ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_ERROR) {
        adxt->ercode = ADXT_ERR_SHRTBUF;
        adxt->stat = ADXT_STAT_ERROR;
    }
    if (adxt->lsc != NULL && LSC_GetStat(adxt->lsc) == LSC_STAT_ERR) {
        adxt->ercode = ADXT_ERR_SHRTBUF;
        adxt->stat = ADXT_STAT_ERROR;
    }
}

/* Tells the decoder when the whole file is read and nothing more comes. (PS2 0x1495A8) */
void ADXT_ExecRdCompChk(ADXT adxt) {
    if (adxt->stm == NULL) {
        return;
    }
    if (ADXT_GetStat(adxt) == ADXT_STAT_STOP) {
        return;
    }
    switch (adxt->pmode) {
    case ADXT_PMODE_FNAME:
    case ADXT_PMODE_AFS:
        if (ADXSTM_GetStat(adxt->stm) == ADXSTM_STAT_END) {
            ADXSJD_TermSupply(adxt->sjd);
        }
        break;
    case ADXT_PMODE_MEM:
        ADXSJD_TermSupply(adxt->sjd);
        break;
    case ADXT_PMODE_SJ:
    case ADXT_PMODE_SLFILE:
        break;
    }
}

void ADXT_ExecHndl(ADXT adxt) {
    ADXCRS_Enter();
    adxt_ExecHndl(adxt);
    ADXCRS_Leave();
}

void adxt_ExecHndl(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080842 adxt_ExecHndl: parameter error");
        return;
    }
    if (adxt->stat == ADXT_STAT_PLAYING) {
        adxt_stat_playing(adxt);
    } else if (adxt->stat == ADXT_STAT_DECINFO) {
        adxt_stat_decinfo(adxt);
    } else if (adxt->stat == ADXT_STAT_PREP) {
        adxt_stat_prep(adxt);
    } else if (adxt->stat == ADXT_STAT_DECEND) {
        adxt_stat_decend(adxt);
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        adxt_stat_playend(adxt);
    }
    ADXT_ExecRdCompChk(adxt);
    ADXT_ExecRdErrChk(adxt);
}
