/* CRI ADXF (adx_fs.c, ADXF/GC Ver.7.30): files that are read in whole sectors through the stream
 * controller (adx_stmc.c), and the tables of the files in AFS archives ("partitions"). A public
 * function ADXF_X calls its worker adxf_X between ADXCRS_Enter and ADXCRS_Leave and stands directly
 * in front of it.
 *
 * The messages name many of the workers. Inferred, after those of their public functions, are the
 * names of adxf_Close, adxf_CloseAll, adxf_ExecServer, adxf_GetFnameFromPt, adxf_GetFsizeByte,
 * adxf_GetPtStatEx, adxf_LoadPartitionNw, adxf_LoadPtNwEx, adxf_Open, adxf_OpenAfs, adxf_OpenRange,
 * adxf_SetReqRdSct and adxf_Tell. */
#include <stddef.h>
#include <string.h>

#include "CRI/adx_f.h"

/* buffer of the running partition load and its size in sectors */
Uint8 *adxf_ldpt_buf = NULL;
Sint32 adxf_ldpt_rdsct = 0;

/* the library's own buffer for a partition load */
Sint8 adxf_ldpt_work[0x2080];

/* A little-endian word of an AFS file. */
#define ADXF_LE32(p) ((p)[0] | ((p)[1] << 8) | ((p)[2] << 16) | ((p)[3] << 24))

Sint32 ADXF_CALC_BYTE2SCT(Sint32 nbyte);
void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm0, Sint32 prm1, Sint32 prm2);
Sint32 adxf_ChkPrmPt(Sint32 ptid, void *ptinfo);
Sint32 adxf_LoadPartitionNw(Sint32 ptid, const Char8 *fname, void *dir, void *ptinfo);
Sint32 adxf_LoadPtNwEx(Sint32 ptid, const Char8 *fname, void *dir, void *ptinfo, void *tmpbuf,
                       Sint32 tbsize);
Sint32 adxf_LoadPtBothNw(Sint32 ptid, Sint32 rd_ptid, Sint32 rd_flid, const Char8 *fname, void *dir,
                         Sint32 ofst, Sint32 fnsct, ADXF_PTINFO *ptinfo, void *tmpbuf,
                         Sint32 tbsize, Sint32 fmg_type);
void adxf_CloseLdptnwHn(void);
Sint32 adxf_GetPtStat(Sint32 ptid);
Sint32 adxf_GetPtStatEx(Sint32 ptid);
ADXF adxf_AllocAdxFs(void);
ADXF adxf_CreateAdxFs(void);
Sint32 adxf_SetFileInfoEx(ADXF adxf, const Char8 *fname, void *dir);
ADXF adxf_Open(const Char8 *fname, void *atr);
Sint32 adxf_SetFileInfoRange(ADXF adxf, const Char8 *fname, void *dir, Sint32 ofst, Sint32 fnsct);
ADXF adxf_OpenRange(const Char8 *fname, void *dir, Sint32 ofst, Sint32 fnsct);
Sint32 adxf_SetAfsFileInfo(ADXF adxf, Sint32 ptid, Sint32 flid);
ADXF adxf_OpenAfs(Sint32 ptid, Sint32 flid);
void adxf_CloseSjStm(ADXF adxf);
void adxf_Close(ADXF adxf);
void adxf_CloseAll(void);
Sint32 adxf_read_sj32(ADXF adxf, Sint32 nsct, SJ sj);
Sint32 adxf_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj);
Sint32 adxf_ReadNw32(ADXF adxf, Sint32 nsct, void *buf);
Sint32 adxf_ReadNw(ADXF adxf, Sint32 nsct, void *buf);
Sint32 adxf_Stop(ADXF adxf);
Sint32 adxf_StopNw(ADXF adxf);
void adxf_ExecOne(ADXF adxf);
void adxf_ExecServer(void);
Sint32 adxf_Seek(ADXF adxf, Sint32 pos, Sint32 type);
Sint32 adxf_Tell(ADXF adxf);
Sint32 adxf_GetFsizeByte(ADXF adxf);
Sint32 adxf_GetNumReqSct(ADXF adxf, Sint32 *seekpos);
Sint32 adxf_GetNumReadSct(ADXF adxf);
Sint32 adxf_GetStat(ADXF adxf);
Sint32 adxf_ChkPrmGfr(Sint32 ptid, Sint32 flid);
Sint32 adxf_GetFnameRangeEx(Sint32 ptid, Sint32 flid, Char8 *fname, void **dir, Sint32 *ofst,
                            Sint32 *fnsct);
Char8 *adxf_GetFnameFromPt(Sint32 ptid);
void adxf_SetReqRdSct(ADXF adxf, Sint32 nsct);

/* Sectors that nbyte bytes occupy. */
Sint32 ADXF_CALC_BYTE2SCT(Sint32 nbyte) {
    Sint32 nsct = nbyte / ADXF_SCT_SIZE;

    if (nbyte % ADXF_SCT_SIZE > 0) {
        nsct++;
    }
    return nsct;
}

/* Records the start (fg 0) or the end (fg 1) of command cmdid with its parameters. */
void adxf_SetCmdHstry(Sint32 cmdid, Sint32 fg, Sint32 prm0, Sint32 prm1, Sint32 prm2) {
    ADXF_CMD_HSTRY *hstry;

    adxf_hstry_no %= ADXF_CMD_HSTRY_MAX;
    hstry = &adxf_cmd_hstry[adxf_hstry_no];
    if (fg == 0) {
        adxf_cmd_ncall[cmdid]++;
    }
    hstry->cmdid = cmdid;
    hstry->fg = fg;
    hstry->ncall = adxf_cmd_ncall[cmdid];
    hstry->prm[0] = prm0;
    hstry->prm[1] = prm1;
    hstry->prm[2] = prm2;
    adxf_hstry_no++;
}

Sint32 adxf_ChkPrmPt(Sint32 ptid, void *ptinfo) {
    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc1("E9040801:partition ID is range outside.(adxf_ChkPrmPt)");
        return ADXF_ERR_PRM;
    }
    if (ptinfo == NULL) {
        ADXERR_CallErrFunc1("E9040802:'ptinfo' is NULL.(adxf_ChkPrmPt)");
        return ADXF_ERR_PRM;
    }
    return ADXF_ERR_OK;
}

/* Starts loading the file table of the AFS file fname as partition ptid. ptinfo is the memory for
 * the table; ADXF_GetPtStat carries the load on. */
Sint32 ADXF_LoadPartitionNw(Sint32 ptid, const Char8 *fname, void *dir, void *ptinfo) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxf_LoadPartitionNw(ptid, fname, dir, ptinfo);
    ADXCRS_Leave();
    return ret;
}

Sint32 adxf_LoadPartitionNw(Sint32 ptid, const Char8 *fname, void *dir, void *ptinfo) {
    void *tmpbuf = (void *)(((Uint32)adxf_ldpt_work + ADXF_DMA_ALIGN) & ~(ADXF_DMA_ALIGN - 1));

    return adxf_LoadPtNwEx(ptid, fname, dir, ptinfo, tmpbuf, ADXF_SCT_SIZE);
}

/* The same with a buffer of the caller. */
Sint32 adxf_LoadPtNwEx(Sint32 ptid, const Char8 *fname, void *dir, void *ptinfo, void *tmpbuf,
                       Sint32 tbsize) {
    return adxf_LoadPtBothNw(ptid, 0, 0, fname, dir, 0, ADXSTM_NSCT_INF, ptinfo, tmpbuf, tbsize,
                             ADXF_FMG_TYPE_SHORT);
}

/* Starts loading partition ptid from the range (ofst, fnsct) of the file fname, or from file
 * rd_flid of the partition rd_ptid when fname is NULL. */
Sint32 adxf_LoadPtBothNw(Sint32 ptid, Sint32 rd_ptid, Sint32 rd_flid, const Char8 *fname, void *dir,
                         Sint32 ofst, Sint32 fnsct, ADXF_PTINFO *ptinfo, void *tmpbuf,
                         Sint32 tbsize, Sint32 fmg_type) {
    Sint32 err;
    Sint32 rd_ofst;
    Sint32 rd_fnsct;

    if (adxf_ldptnw_last_stat == ADXF_STAT_READING) {
        ADXERR_CallErrFunc1("E20040917 : It is impossible to load AFS files in parallel.");
        return ADXF_ERR_FATAL;
    }
    if (adxf_ldptnw_hn != NULL) {
        adxf_Close(adxf_ldptnw_hn);
        adxf_ldptnw_hn = NULL;
    }
    adxf_ldptnw_ptid = -1;
    adxf_ldptnw_last_stat = ADXF_STAT_STOP;
    if (tmpbuf == NULL) {
        ADXERR_CallErrFunc1("E1110701:'tmpbuf' is null.(load partition)");
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return ADXF_ERR_PRM;
    }
    if (tbsize <= 0) {
        ADXERR_CallErrFunc1("E1110702:'tbsize' <= 0.(load partition)");
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return ADXF_ERR_PRM;
    }
    err = adxf_ChkPrmPt(ptid, ptinfo);
    if (err < 0) {
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return err;
    }
    /* (sic) never true, as the number was set back above */
    if (adxf_ldptnw_ptid >= 0) {
        ADXERR_CallErrFunc1("E0042401:multi-load partition.(load partition)");
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return ADXF_ERR_FATAL;
    }

    adxf_ldptnw_last_stat = ADXF_STAT_READING;
    adxf_ldptnw_ptid = ptid;
    adxf_flno = 0;
    memset(ptinfo, 0, sizeof(ADXF_PTINFO));
    adxf_ptinfo[ptid] = ptinfo;
    ptinfo->next = NULL;
    if (fname == NULL) {
        adxf_ldptnw_hn = adxf_OpenAfs(rd_ptid, rd_flid);
        if (adxf_ldptnw_hn == NULL) {
            ADXERR_CallErrFunc1("E9040804:can't open file.(load partition)");
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return ADXF_ERR_FATAL;
        }
        err = adxf_GetFnameRangeEx(rd_ptid, rd_flid, ptinfo->fname, &dir, &rd_ofst, &rd_fnsct);
        if (err < 0) {
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return err;
        }
        ptinfo->ofst = rd_ofst;
    } else {
        adxf_ldptnw_hn = adxf_OpenRange(fname, dir, ofst, fnsct);
        if (adxf_ldptnw_hn == NULL) {
            ADXERR_CallErrFunc1("E9040804:can't open file.(load partition)");
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            return ADXF_ERR_FATAL;
        }
        strncpy(ptinfo->fname, fname, ADXF_FNAME_MAX);
        ptinfo->ofst = ofst;
    }
    ptinfo->curdir = dir;
    ptinfo->type = 0;
    ptinfo->fmg_type = fmg_type;
    adxf_ldpt_buf = tmpbuf;
    adxf_ldpt_rdsct = tbsize / ADXF_SCT_SIZE;
    err = adxf_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, adxf_ldpt_buf);
    if (err < 0) {
        adxf_Close(adxf_ldptnw_hn);
        adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
        return err;
    }
    ptinfo->nfile = 0;
    return ADXF_ERR_OK;
}

/* Closes the file of the partition load. */
void adxf_CloseLdptnwHn(void) {
    adxf_Close(adxf_ldptnw_hn);
    adxf_ldptnw_hn = NULL;
    adxf_flno = 0;
    adxf_ldpt_rdsct = 0;
}

Sint32 ADXF_GetPtStat(Sint32 ptid) {
    Sint32 stat;

    ADXCRS_Enter();
    stat = adxf_GetPtStat(ptid);
    ADXCRS_Leave();
    return stat;
}

Sint32 adxf_GetPtStat(Sint32 ptid) {
    return adxf_GetPtStatEx(ptid);
}

/* Carries the load of partition ptid on and returns its status: takes the number of sectors of each
 * file from the part of the AFS header that has arrived and reads the next part until every file is
 * known. The name follows ADXF_GetPtStatEx in an unstripped PS2 binary of Sonic Heroes, whose older
 * library has no workers. */
Sint32 adxf_GetPtStatEx(Sint32 ptid) {
    ADXF_PTINFO *ptinfo;
    Uint16 *fsizes_short = NULL;
    Uint16 *top_short = NULL;
    Sint32 *fsizes_long = NULL;
    Sint32 *top_long = NULL;
    Sint32 stat;
    Sint32 nsct;
    Sint32 i;
    Sint32 n;

    if (ptid != adxf_ldptnw_ptid) {
        ADXERR_CallErrFunc1("E0041303:illigal parameter 'ptid'.(adxf_GetPtStat)");
        return ADXF_ERR_PRM;
    }
    if (adxf_ldptnw_hn == NULL && adxf_ldptnw_ptid != -1) {
        return adxf_ldptnw_last_stat;
    }
    stat = adxf_GetStat(adxf_ldptnw_hn);
    adxf_ldptnw_last_stat = stat;
    if (stat != ADXF_STAT_READEND) {
        return stat;
    }

    ptinfo = adxf_ptinfo[ptid];
    if (ptinfo->fmg_type == ADXF_FMG_TYPE_LONG) {
        top_long = &ptinfo->top;
        fsizes_long = top_long + 1;
    } else {
        top_short = (Uint16 *)&ptinfo->top;
        fsizes_short = top_short + 1;
    }

    if (ptinfo->nfile == 0) {
        /* the first part starts with the tag, the number of files and the offset of the first */
        if (memcmp(adxf_ldpt_buf, "AFS", 3) != 0) {
            ADXERR_CallErrFunc1("E0040701:Illigal format(not AFS).(adxf_GetPtStat)");
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_CloseLdptnwHn();
            return adxf_ldptnw_last_stat;
        }
        if (ADXF_LE32(&adxf_ldpt_buf[4]) > ADXF_FILE_MAX) {
            ADXERR_CallErrFunc1("E0040702:Illigal number of file.(adxf_GetPtStat)");
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_CloseLdptnwHn();
            return adxf_ldptnw_last_stat;
        }
        ptinfo->nfile = ptinfo->nentry = ADXF_LE32(&adxf_ldpt_buf[4]);
        if (ptinfo->fmg_type == ADXF_FMG_TYPE_LONG) {
            ptinfo->size = ADXF_CALC_PTINFO_FMGL_SIZE(ptinfo->nfile);
        } else {
            ptinfo->size = ADXF_CALC_PTINFO_SIZE(ptinfo->nfile);
        }
        if (ptinfo->fmg_type == ADXF_FMG_TYPE_LONG) {
            *top_long = ADXF_LE32(&adxf_ldpt_buf[8]) / ADXF_SCT_SIZE;
        } else {
            *top_short = ADXF_LE32(&adxf_ldpt_buf[8]) / ADXF_SCT_SIZE;
        }
        i = 3;
    } else {
        i = 1;
    }

    /* the offset and the size of each file follow; i is the index of a size */
    n = (adxf_ldpt_rdsct * ADXF_SCT_SIZE) / 4;
    while (i < n) {
        if (ptinfo->fmg_type == ADXF_FMG_TYPE_LONG) {
            fsizes_long[adxf_flno++] = ADXF_CALC_BYTE2SCT(ADXF_LE32(&adxf_ldpt_buf[i * 4]));
        } else {
            nsct = ADXF_CALC_BYTE2SCT(ADXF_LE32(&adxf_ldpt_buf[i * 4]));
            if (nsct & 0xFFFF0000) {
                ADXERR_CallErrFunc1(
                    "E2122501:AFS file has 128MB or more of inside file.(adxf_GetPtStat)");
                adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
                adxf_CloseLdptnwHn();
                return adxf_ldptnw_last_stat;
            }
            fsizes_short[adxf_flno++] = nsct;
        }
        if (adxf_flno >= ptinfo->nfile) {
            adxf_ldptnw_last_stat = ADXF_STAT_READEND;
            adxf_CloseLdptnwHn();
            break;
        }
        i += 2;
    }

    if (i >= n) {
        /* the part is used up and files are left */
        if (adxf_ReadNw(adxf_ldptnw_hn, adxf_ldpt_rdsct, adxf_ldpt_buf) < 0) {
            adxf_ldptnw_last_stat = ADXF_STAT_ERROR;
            adxf_CloseLdptnwHn();
        } else {
            adxf_ldptnw_last_stat = adxf_ldptnw_hn->stat;
        }
    }
    return adxf_ldptnw_last_stat;
}

/* The first unused handle, NULL when all are in use. */
ADXF adxf_AllocAdxFs(void) {
    ADXF adxf = NULL;
    Sint32 i;

    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == 0) {
            adxf = &adxf_obj[i];
            break;
        }
    }
    return adxf;
}

/* Takes an unused handle and gives it a stream controller. */
ADXF adxf_CreateAdxFs(void) {
    ADXF adxf;
    ADXSTM stm;

    adxf = adxf_AllocAdxFs();
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E04041201:not enough ADXF handle (adxf_CreateAdxFs)");
        return NULL;
    }
    stm = ADXSTM_Create(NULL, 0x100);
    adxf->stm = stm;
    if (stm == NULL) {
        ADXERR_CallErrFunc1("E02111001:can't create stm handle (adxf_CreateAdxFs)");
        return NULL;
    }
    adxf->stat = ADXF_STAT_STOP;
    adxf->rdstpos = 0;
    adxf->rqsct = 0;
    adxf->rdsct = 0;
    adxf->rqrdsct = ADXF_DEF_REQ_RD_SCT;
    adxf->sjflag = 0;
    adxf->sj = NULL;
    adxf->stopnw_flg = 0;
    adxf->used = 1;
    return adxf;
}

/* Binds the handle to the whole file fname. (PS2 0x139C10) */
Sint32 adxf_SetFileInfoEx(ADXF adxf, const Char8 *fname, void *dir) {
    if (fname == NULL) {
        ADXERR_CallErrFunc1("E9081901:illigal parameter fname=null.(adxf_SetFileInfoEx)");
        return ADXF_ERR_FATAL;
    }
    adxf->dir = dir;
    adxf->fname = fname;
    adxf->skpos = 0;
    ADXSTM_BindFile(adxf->stm, fname, dir, 0, ADXSTM_NSCT_INF);
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
        ADXSTM_ReleaseFile(adxf->stm);
        return ADXF_ERR_FATAL;
    }
    adxf->fsize = ADXSTM_GetFileLen(adxf->stm);
    adxf->fnsct = ADXSTM_GetFileSct(adxf->stm);
    adxf->bind_ofst = 0;
    adxf->bind_nsct = adxf->fnsct;
    return ADXF_ERR_OK;
}

ADXF ADXF_Open(const Char8 *fname, void *atr) {
    ADXF adxf;

    ADXCRS_Enter();
    adxf = adxf_Open(fname, atr);
    ADXCRS_Leave();
    return adxf;
}

/* (PS2 0x139D08) */
ADXF adxf_Open(const Char8 *fname, void *atr) {
    ADXF adxf;

    adxf_SetCmdHstry(ADXF_CMD_OPEN, 0, (Sint32)fname, (Sint32)atr, -1);
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL && adxf_SetFileInfoEx(adxf, fname, atr) < 0) {
        adxf_Close(adxf);
        adxf = NULL;
    }
    adxf_SetCmdHstry(ADXF_CMD_OPEN, 1, (Sint32)fname, (Sint32)atr, -1);
    return adxf;
}

/* Binds the handle to fnsct sectors of the file fname from sector ofst on. (name inferred) */
Sint32 adxf_SetFileInfoRange(ADXF adxf, const Char8 *fname, void *dir, Sint32 ofst, Sint32 fnsct) {
    adxf->ofst = ofst;
    adxf->dir = dir;
    adxf->fname = fname;
    adxf->bind_nsct = fnsct;
    adxf->bind_ofst = ofst;
    adxf->skpos = 0;
    ADXSTM_BindFile(adxf->stm, adxf->fname, adxf->dir, adxf->bind_ofst, adxf->bind_nsct);
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
        ADXSTM_ReleaseFile(adxf->stm);
        return ADXF_ERR_FATAL;
    }
    adxf->fnsct = fnsct;
    adxf->fsize = fnsct * ADXF_SCT_SIZE;
    return ADXF_ERR_OK;
}

ADXF adxf_OpenRange(const Char8 *fname, void *dir, Sint32 ofst, Sint32 fnsct) {
    ADXF adxf;

    adxf_SetCmdHstry(ADXF_CMD_OPEN, 0, (Sint32)fname, (Sint32)dir, -1);
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL && adxf_SetFileInfoRange(adxf, fname, dir, ofst, fnsct) < 0) {
        adxf_Close(adxf);
        adxf = NULL;
    }
    adxf_SetCmdHstry(ADXF_CMD_OPEN, 1, (Sint32)fname, (Sint32)dir, -1);
    return adxf;
}

/* Binds the handle to file flid of partition ptid. */
Sint32 adxf_SetAfsFileInfo(ADXF adxf, Sint32 ptid, Sint32 flid) {
    Char8 fname[ADXF_FNAME_MAX];
    Sint32 fnsct;
    Sint32 ofst;
    void *dir;

    if (adxf_GetFnameRangeEx(ptid, flid, fname, &dir, &ofst, &fnsct) < 0) {
        return ADXF_ERR_PRM;
    }
    adxf->ofst = ofst;
    adxf->dir = dir;
    adxf->fname = adxf_GetFnameFromPt(ptid);
    adxf->bind_nsct = fnsct;
    adxf->bind_ofst = ofst;
    adxf->skpos = 0;
    ADXSTM_BindFile(adxf->stm, adxf->fname, adxf->dir, adxf->bind_ofst, adxf->bind_nsct);
    if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
        ADXSTM_ReleaseFile(adxf->stm);
        return ADXF_ERR_FATAL;
    }
    adxf->fnsct = fnsct;
    adxf->fsize = fnsct * ADXF_SCT_SIZE;
    return ADXF_ERR_OK;
}

ADXF adxf_OpenAfs(Sint32 ptid, Sint32 flid) {
    ADXF adxf;

    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, 0, ptid, flid, -1);
    adxf = adxf_CreateAdxFs();
    if (adxf != NULL && adxf_SetAfsFileInfo(adxf, ptid, flid) < 0) {
        adxf_Close(adxf);
        adxf = NULL;
    }
    adxf_SetCmdHstry(ADXF_CMD_OPEN_AFS, 1, ptid, flid, -1);
    return adxf;
}

/* Destroys the stream joint of a finished read unless it belongs to the caller. */
void adxf_CloseSjStm(ADXF adxf) {
    SJ sj;

    if (adxf->sj != NULL && adxf->sjflag == 0) {
        if (adxf_ocbi_fg == 1) {
            ADXF_Ocbi(adxf->buf, adxf->bsize);
        }
        sj = adxf->sj;
        adxf->sj = NULL;
        SJ_Destroy(sj);
    }
}

/* Stops a running read, gives the stream controller back and clears the handle. */
void adxf_Close(ADXF adxf) {
    ADXSTM stm;

    adxf_SetCmdHstry(ADXF_CMD_CLOSE, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        return;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        adxf_Stop(adxf);
    }
    if (adxf->stm != NULL) {
        adxf->used = 0;
        stm = adxf->stm;
        adxf->stm = NULL;
        ADXSTM_ReleaseFile(stm);
        ADXSTM_Destroy(stm);
    }
    memset(adxf, 0, sizeof(ADX_FS));
    adxf_SetCmdHstry(ADXF_CMD_CLOSE, 1, (Sint32)adxf, -1, -1);
}

void ADXF_CloseAll(void) {
    ADXCRS_Enter();
    adxf_CloseAll();
    ADXCRS_Leave();
}

void adxf_CloseAll(void) {
    Sint32 i;

    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == 1) {
            adxf_Close(&adxf_obj[i]);
        }
    }
}

/* Starts reading nsct sectors, or those that are left, from the current position into sj. Returns
 * the number of sectors, 0 at the end of the file. */
Sint32 adxf_read_sj32(ADXF adxf, Sint32 nsct, SJ sj) {
    Sint32 rqsct;

    if (ADXSTM_GetStat(adxf->stm) != ADXSTM_STAT_PREP) {
        ADXSTM_Stop(adxf->stm);
    }
    ADXCRS_Lock();
    adxf->rdstpos = adxf->ofst + adxf->skpos;
    adxf->rqsct = (nsct < adxf->fnsct - adxf->skpos) ? nsct : adxf->fnsct - adxf->skpos;
    adxf->rdsct = 0;
    if (adxf->rqsct == 0) {
        adxf->stat = ADXF_STAT_READEND;
        rqsct = 0;
    } else {
        ADXSTM_SetEos(adxf->stm, -1);
        ADXSTM_SetSj(adxf->stm, sj);
        ADXSTM_SetReqRdSize(adxf->stm, adxf->rqrdsct);
        adxf->stat = ADXF_STAT_READING;
        adxf->stopnw_flg = 0;
        ADXSTM_SetPause(adxf->stm, 0);
        ADXSTM_Seek(adxf->stm, adxf->skpos);
        ADXSTM_Start2(adxf->stm, adxf->rqsct);
        rqsct = adxf->rqsct;
    }
    ADXCRS_Unlock();
    return rqsct;
}

Sint32 ADXF_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxf_ReadSj32(adxf, nsct, sj);
    ADXCRS_Leave();
    return ret;
}

/* Starts a read into a stream joint of the caller. (PS2 0x13A448) */
Sint32 adxf_ReadSj32(ADXF adxf, Sint32 nsct, SJ sj) {
    Sint32 rqsct;

    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040811:'adxf' is NULL.(adxf_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc1("E9040812:'nsct'is negative.(adxf_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (sj == NULL) {
        ADXERR_CallErrFunc1("E9040813:'sj'is NULL.(adxf_ReadSj32)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return ADXF_ERR_OK;
    }
    rqsct = adxf_read_sj32(adxf, nsct, sj);
    adxf->sjflag = 1;
    return rqsct;
}

/* Starts a read into buf through a ring buffer of its own over buf. */
Sint32 adxf_ReadNw32(ADXF adxf, Sint32 nsct, void *buf) {
    SJ sj;
    Sint32 bsize;
    Sint32 rqsct;

    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, 0, (Sint32)adxf, nsct, (Sint32)buf);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040816:'adxf' is NULL.(adxf_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (nsct < 0) {
        ADXERR_CallErrFunc1("E9040817:'nsct' is negative.(adxf_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (buf == NULL) {
        ADXERR_CallErrFunc1("E9040818:'buf' is NULL.(adxf_ReadNw32)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        return ADXF_ERR_OK;
    }
    if (adxf->sj != NULL) {
        ADXERR_CallErrFunc1("E9040821:'sj' must be NULL.(adxf_ReadNw32)");
        return ADXF_ERR_FATAL;
    }

    bsize = nsct * ADXF_SCT_SIZE;
    sj = SJRBF_Create(buf, bsize, 0);
    if (sj == NULL) {
        return ADXF_ERR_INTERNAL;
    }
    ADXCRS_Lock();
    adxf->buf = buf;
    adxf->bsize = bsize;
    adxf->sj = sj;
    if (adxf_ocbi_fg == 1) {
        ADXF_Ocbi(adxf->buf, adxf->bsize);
    }
    rqsct = adxf_read_sj32(adxf, nsct, adxf->sj);
    if (rqsct <= 0) {
        /* nothing to read */
        ADXCRS_Lock();
        sj = adxf->sj;
        if (sj != NULL) {
            SJ_Destroy(sj);
            adxf->sj = NULL;
        }
        ADXCRS_Unlock();
    }
    adxf->sjflag = 0;
    ADXCRS_Unlock();
    adxf_SetCmdHstry(ADXF_CMD_READ_NW32, 1, (Sint32)adxf, nsct, (Sint32)buf);
    return rqsct;
}

Sint32 adxf_ReadNw(ADXF adxf, Sint32 nsct, void *buf) {
    if ((Uint32)buf & (ADXF_DMA_ALIGN - 1)) {
        ADXERR_CallErrFunc1("E0120401:'buf' isn't 32byte alignment.(adxf_ReadNw)");
        return ADXF_ERR_PRM;
    }
    return adxf_ReadNw32(adxf, nsct, buf);
}

/* Stops a read and counts the sectors that have arrived. Returns the position. */
Sint32 adxf_Stop(ADXF adxf) {
    adxf_SetCmdHstry(ADXF_CMD_STOP, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040822:'adxf' is NULL.(adxf_Stop)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat != ADXF_STAT_STOP) {
        if (adxf->stat == ADXF_STAT_READEND) {
            adxf->stat = ADXF_STAT_STOP;
        } else {
            if (adxf->stm == NULL) {
                ADXERR_CallErrFunc1("E9040823:'adxf->stm' is NULL.(adxf_Stop)");
                return ADXF_ERR_FATAL;
            }
            ADXSTM_Stop(adxf->stm);
            ADXCRS_Lock();
            adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
            adxf_CloseSjStm(adxf);
            adxf->stat = ADXF_STAT_STOP;
            ADXCRS_Unlock();
            adxf_SetCmdHstry(ADXF_CMD_STOP, 1, (Sint32)adxf, -1, -1);
        }
    }
    return adxf->skpos;
}

Sint32 ADXF_StopNw(ADXF adxf) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxf_StopNw(adxf);
    ADXCRS_Leave();
    return ret;
}

/* Asks for the stop of a read; adxf_ExecOne completes it. (PS2 0x13A928) */
Sint32 adxf_StopNw(ADXF adxf) {
    adxf_SetCmdHstry(ADXF_CMD_STOP_NW, 0, (Sint32)adxf, -1, -1);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E2092301:'adxf' is NULL.(adxf_StopNw)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat != ADXF_STAT_STOP) {
        if (adxf->stat == ADXF_STAT_READEND) {
            adxf->stat = ADXF_STAT_STOP;
        } else {
            if (adxf->stm == NULL) {
                ADXERR_CallErrFunc1("E2092302:'adxf->stm' is NULL.(adxf_StopNw)");
                return ADXF_ERR_FATAL;
            }
            ADXSTM_StopNw(adxf->stm);
            adxf->stopnw_flg = 1;
            adxf_SetCmdHstry(ADXF_CMD_STOP_NW, 1, (Sint32)adxf, -1, -1);
        }
    }
    return adxf->skpos;
}

/* Follows the stream of a running read and completes a stop that ADXF_StopNw has asked for. */
void adxf_ExecOne(ADXF adxf) {
    if (adxf->stat == ADXF_STAT_READING) {
        adxf->stat = ADXSTM_GetStat(adxf->stm);
        adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
        if (adxf->stat == ADXF_STAT_READEND || adxf->stat == ADXF_STAT_ERROR) {
            adxf->skpos += adxf->rdsct;
            adxf_CloseSjStm(adxf);
        }
    }
    if (adxf->stopnw_flg == 1 && ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_PREP) {
        adxf->rdsct = ADXSTM_Tell(adxf->stm) - adxf->skpos;
        adxf_CloseSjStm(adxf);
        adxf->stat = ADXF_STAT_STOP;
        adxf->stopnw_flg = 0;
    }
}

void ADXF_ExecServer(void) {
    ADXCRS_Enter();
    adxf_ExecServer();
    ADXCRS_Leave();
}

void adxf_ExecServer(void) {
    Sint32 i;

    ADXCRS_Lock();
    for (i = 0; i < ADXF_OBJ_MAX; i++) {
        if (adxf_obj[i].used == 1) {
            adxf_ExecOne(&adxf_obj[i]);
        }
    }
    ADXCRS_Unlock();
}

Sint32 ADXF_Seek(ADXF adxf, Sint32 pos, Sint32 type) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxf_Seek(adxf, pos, type);
    ADXCRS_Leave();
    return ret;
}

/* Moves the position, given in sectors, and keeps it inside the file. (PS2 0x13AB98) */
Sint32 adxf_Seek(ADXF adxf, Sint32 pos, Sint32 type) {
    adxf_SetCmdHstry(ADXF_CMD_SEEK, 0, (Sint32)adxf, pos, type);
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040825:'adxf' is NULL.(adxf_Seek)");
        return ADXF_ERR_PRM;
    }
    if (adxf->stat == ADXF_STAT_READING) {
        adxf_Stop(adxf);
    }
    if (type == ADXF_SEEK_SET) {
        adxf->skpos = pos;
    } else if (type == ADXF_SEEK_CUR) {
        adxf->skpos += pos;
    } else if (type == ADXF_SEEK_END) {
        adxf->skpos = adxf->fnsct + pos;
    } else {
        ADXERR_CallErrFunc1("E9040826:'type' is illigal.(adxf_Seek)");
        return ADXF_ERR_PRM;
    }
    if (adxf->skpos < 0) {
        adxf->skpos = 0;
    } else if (adxf->skpos > adxf->fnsct) {
        adxf->skpos = adxf->fnsct;
    }
    adxf_SetCmdHstry(ADXF_CMD_SEEK, 1, (Sint32)adxf, pos, type);
    return adxf->skpos;
}

Sint32 ADXF_Tell(ADXF adxf) {
    Sint32 pos;

    ADXCRS_Enter();
    pos = adxf_Tell(adxf);
    ADXCRS_Leave();
    return pos;
}

/* The position in sectors. (PS2 0x13ACE8) */
Sint32 adxf_Tell(ADXF adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040827:'adxf' is NULL.(ADXF_Tell)");
        return ADXF_ERR_PRM;
    }
    return adxf->skpos;
}

Sint32 ADXF_GetFsizeByte(ADXF adxf) {
    Sint32 fsize;

    ADXCRS_Enter();
    fsize = adxf_GetFsizeByte(adxf);
    ADXCRS_Leave();
    return fsize;
}

/* The size of the file in bytes. If it is not known yet, the file is opened first.
 * (PS2 0x13ADC8) */
Sint32 adxf_GetFsizeByte(ADXF adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040828:'adxf' is NULL.(adxf_GetFsizeSct)");
        return ADXF_ERR_PRM;
    }
    if (adxf->fsize >= ADXSTM_NSCT_INF * ADXF_SCT_SIZE) {
        ADXSTM_OpenCvfs(adxf->stm);
        if (ADXSTM_GetStat(adxf->stm) == ADXSTM_STAT_ERROR) {
            return ADXF_ERR_FSIZE;
        }
    }
    adxf->fsize = ADXSTM_GetFileLen(adxf->stm);
    return adxf->fsize;
}

Sint32 ADXF_GetNumReqSct(ADXF adxf, Sint32 *seekpos) {
    Sint32 nsct;

    ADXCRS_Enter();
    nsct = adxf_GetNumReqSct(adxf, seekpos);
    ADXCRS_Leave();
    return nsct;
}

/* The number of sectors that the last read has asked for, and their position. (PS2 0x13AE88) */
Sint32 adxf_GetNumReqSct(ADXF adxf, Sint32 *seekpos) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040830:'adxf' is NULL.(adxf_GetNumReqSct)");
        *seekpos = 0;
        return ADXF_ERR_PRM;
    }
    *seekpos = adxf->rdstpos;
    return adxf->rqsct;
}

Sint32 ADXF_GetNumReadSct(ADXF adxf) {
    Sint32 nsct;

    ADXCRS_Enter();
    nsct = adxf_GetNumReadSct(adxf);
    ADXCRS_Leave();
    return nsct;
}

/* The number of sectors that have arrived. (PS2 0x13AF10) */
Sint32 adxf_GetNumReadSct(ADXF adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040831:'adxf' is NULL.(adxf_GetNumReadSct)");
        return ADXF_ERR_PRM;
    }
    return adxf->rdsct;
}

Sint32 adxf_GetStat(ADXF adxf) {
    if (adxf == NULL) {
        ADXERR_CallErrFunc1("E9040832:'adxf' is NULL.(adxf_GetStat)");
        return ADXF_ERR_PRM;
    }
    return adxf->stat;
}

/* Checks the parameters of ADXF_GetFnameRange(Ex): partition ptid is loaded and has file flid. */
Sint32 adxf_ChkPrmGfr(Sint32 ptid, Sint32 flid) {
    ADXF_PTINFO *ptinfo;

    if (ptid < 0 || ptid >= ADXF_PART_MAX) {
        ADXERR_CallErrFunc1("E9040828:'ptid' is range outside.");
        return ADXF_ERR_PRM;
    }
    ptinfo = adxf_ptinfo[ptid];
    if (ptinfo == NULL) {
        ADXERR_CallErrFunc1("E9040828:'ptid' is range outside.");
        return ADXF_ERR_PRM;
    }
    if (flid < 0 || flid >= ptinfo->nfile) {
        ADXERR_CallErrFunc1("E9040828:'flid' is range outside.");
        return ADXF_ERR_PRM;
    }
    return ADXF_ERR_OK;
}

Sint32 ADXF_GetFnameRangeEx(Sint32 ptid, Sint32 flid, Char8 *fname, void **dir, Sint32 *ofst,
                            Sint32 *fnsct) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxf_GetFnameRangeEx(ptid, flid, fname, dir, ofst, fnsct);
    ADXCRS_Leave();
    return ret;
}

/* The name and the directory of the AFS file and the range of sectors that file flid of partition
 * ptid has in it. If there is no such file, the directory is NULL and the range (-1, -1). */
Sint32 adxf_GetFnameRangeEx(Sint32 ptid, Sint32 flid, Char8 *fname, void **dir, Sint32 *ofst,
                            Sint32 *fnsct) {
    ADXF_PTINFO *ptinfo;
    Sint32 ret;
    Uint32 offset;
    Uint16 *top_short;
    Uint16 *fsizes_short;
    Uint32 *top_long;
    Uint32 *fsizes_long;
    Sint32 i;

    ret = adxf_ChkPrmGfr(ptid, flid);
    if (ret < 0) {
        *dir = NULL;
        *ofst = -1;
        *fnsct = -1;
        return ret;
    }
    ptinfo = adxf_ptinfo[ptid];
    if (ptinfo->fmg_type == ADXF_FMG_TYPE_LONG) {
        top_long = (Uint32 *)&ptinfo->top;
        fsizes_long = top_long + 1;
        offset = *top_long;
        for (i = 0; i < flid; i++) {
            offset += fsizes_long[i];
        }
        *fnsct = fsizes_long[flid];
    } else {
        top_short = (Uint16 *)&ptinfo->top;
        fsizes_short = top_short + 1;
        offset = *top_short;
        for (i = 0; i < flid; i++) {
            offset += fsizes_short[i];
        }
        *fnsct = fsizes_short[flid];
    }
    strncpy(fname, ptinfo->fname, ADXF_FNAME_MAX);
    *dir = ptinfo->curdir;
    *ofst = ptinfo->ofst + offset;
    return ret;
}

/* (PS2 0x13B2A0) */
Char8 *ADXF_GetFnameFromPt(Sint32 ptid) {
    Char8 *ret;

    ADXCRS_Enter();
    ret = adxf_GetFnameFromPt(ptid);
    ADXCRS_Leave();
    return ret;
}

Char8 *adxf_GetFnameFromPt(Sint32 ptid) {
    return adxf_ptinfo[ptid]->fname;
}

void ADXF_SetReqRdSct(ADXF adxf, Sint32 nsct) {
    ADXCRS_Enter();
    adxf_SetReqRdSct(adxf, nsct);
    ADXCRS_Leave();
}

/* Sets how many sectors the stream controller reads at a time. (PS2 0x13B340) */
void adxf_SetReqRdSct(ADXF adxf, Sint32 nsct) {
    if (adxf->stat == ADXF_STAT_READING) {
        ADXERR_CallErrFunc1("E0041201:state is reading(ADXF_SetReqRdSct)");
        return;
    }
    adxf->rqrdsct = nsct;
}
