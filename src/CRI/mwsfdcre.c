/* CRI Sofdec MW player creation and destruction (mwsfdcre.c): the creation of the SFD handle, the
 * converter and the other parts of a player, the work they are carved from, and their destruction.
 *
 * The functions, their structure and most names follow the Resident Evil 4 GameCube decompilation
 * of the same file. This version differs from it in the player handle layout, in the creation
 * checks (the frame pool limit) and in the order of the functions. Of the static functions only
 * mwsfcre_CreateSfd exists outside of inline expansions here. The PlayStation 2 release
 * (SLUS-21261) has the same Sofdec version compiled without automatic inlining and keeps all of
 * them as functions of their own, in this order; "PS2" at the end of a comment gives the address
 * there.
 *
 * The names of the static functions are those of the PlayStation 2 build of Sonic Heroes, taken
 * from the Sonic Heroes decompilation (see docs/PROVENANCE.md). That game has an older version of
 * this file with its functions in the same order. mwsfcre_IsUseAdxt and mwsfcre_DestroyPly have no
 * counterpart there and inferred names.
 *
 * The unit is compiled with deferred inlining, so the functions are defined in the reverse of their
 * order in .text. In .bss the two variables with an initialiser come first, the others in the
 * reverse of their order here.
 *
 * The original object also held functions that the linker removed. mwPlySetFrmBuf and
 * mwPlyAttachPicUsrBuf are written after the code of the PlayStation 2 release; mwPlyGetHdrInf is
 * represented by a stand-in. */
#include <string.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/mwstm.h"

/* Driver tables of the three file types, in driver order (unused slots are null). */
static const SFD_TR_IF *const mwsfd_mps_trsetup[SFD_TR_NUM] = {
    &SFD_tr_in_mem, &SFD_tr_sd_mps,  &SFD_tr_vd_mpv,    &SFD_tr_ad_adxt, NULL,
    NULL,           &SFD_tr_vo_manu, &SFD_tr_ao_auto_p, &SFD_tr_uo,
};
static const SFD_TR_IF *const mwsfd_mpv_trsetup[SFD_TR_NUM] = {
    &SFD_tr_in_mem, NULL, &SFD_tr_vd_mpv, NULL, NULL, NULL, &SFD_tr_vo_manu, NULL, NULL,
};
static const SFD_TR_IF *const mwsfd_vonlysfd_trsetup[SFD_TR_NUM] = {
    &SFD_tr_in_mem, &SFD_tr_sd_mps,  &SFD_tr_vd_mpv, NULL,       NULL,
    NULL,           &SFD_tr_vo_manu, NULL,           &SFD_tr_uo,
};

#define MWSFD_HNWORK_SIZE 0x4000
#define MWSFD_PICUSR_SIZE 0x800
#define MWSFD_PICUSR_UNIT 0x40
#define MWSFD_FNAME_SIZE 0x100
#define MWSFD_AINFSJ_BSIZE 0x20000

/* Creation parameters of the SFD handle of each file type; mwsfcre_CreateSfd fills in the
 * buffers. The const tables are passed through the shared runtime interface; these sites remove
 * their const qualification without changing their readonly storage. */
static SFD_CREPRM mwsfd_sfdmps_crepara = {
    (SFD_TR_IF **)mwsfd_mps_trsetup,         /* trif_tbl */
    0,                                       /* adr, set at creation */
    {0x10000, 0x50800, 0x12000, 0, 0, 0, 0}, /* size */
    0,                                       /* x24 */
    0x800,                                   /* unit */
    3,                                       /* x2c */
    0,                                       /* x30 */
    0,                                       /* x34 */
    3,                                       /* x38 */
    NULL,                                    /* hnwork */
    0,                                       /* hnwksiz */
};
static SFD_CREPRM mwsfd_sfdmpv_crepara = {
    (SFD_TR_IF **)mwsfd_mpv_trsetup,         /* trif_tbl */
    0,                                       /* adr, set at creation */
    {0x10000, 0x50800, 0x12000, 0, 0, 0, 0}, /* size */
    0,                                       /* x24 */
    0x800,                                   /* unit */
    3,                                       /* x2c */
    0,                                       /* x30 */
    0,                                       /* x34 */
    3,                                       /* x38 */
    NULL,                                    /* hnwork */
    0,                                       /* hnwksiz */
};
static SFD_CREPRM mwsfd_vonlysfd_crepara = {
    (SFD_TR_IF **)mwsfd_vonlysfd_trsetup,    /* trif_tbl */
    0,                                       /* adr, set at creation */
    {0x10000, 0x50800, 0x12000, 0, 0, 0, 0}, /* size */
    0,                                       /* x24 */
    0x800,                                   /* unit */
    3,                                       /* x2c */
    0,                                       /* x30 */
    0,                                       /* x34 */
    3,                                       /* x38 */
    NULL,                                    /* hnwork */
    0,                                       /* hnwksiz */
};
static SFMPV_PARA mwsfd_mpvpara = {0xC0, 0xF0, 0x160, 0x1E0, 0, 0x160, 0x1E0, 4, 0};
static SFADXT_PARA mwsfd_adxtpara = {0x5DCC, 0x120, NULL, 2, 0xBB80, 0xC1C0, NULL};
static Sint32 mwsfd_packsize = 0x800;

/* user-supplied frame buffers (mwPlySetFrmBuf): their number, 0 for none, and their size */
static Sint32 mwsfdcre_bufnum = 0;
static Sint32 mwsfdcre_bufsize = 0;

/* component buffer sizes decided by mwsfcre_CreateSfd */
static Uint32 mwsfd_sisjadr; /* 64-byte aligned start of the stream joint ring buffer */
static Sint32 sjb;           /* file stream joint ring buffer */
static Sint32 sib;           /* system input buffer */
static Sint32 vib;           /* video input buffer */
static Sint32 aib;           /* audio input buffer */
static Sint32 rfb;           /* reference frame buffers */
static Sint32 tab;           /* decoded frame buffers */
static Sint32 adxwk;         /* ADXT work */
static Sint32 adxibuf;       /* ADXT input ring buffer */

/* user-supplied frame buffers: two reference frames, then the decoded frames */
static void *mwsfdcre_bufptr[16];

static Sint32 mwsfcre_ConvBufFmtFromMwsfd(Sint32 buffmt);
static Bool mwsfcre_IsUseAdxt(Sint32 ftype);
static void mwsfcre_SetupInnerPicUsrBuf(MWPLY mwply, void *buf, Sint32 bsize, Sint32 usize);
static Sint32 mwsfcre_IsOkUsrMalloc(MWSFD_CRPRM *cprm);
static void mwsfcre_InitMemMng(MWPLY mwply, MWSFD_CRPRM *cprm);
static Bool mwsfcre_IsOkCprm(MWSFD_CRPRM *cprm);
static void mwsfcre_DestroyPly(MWPLY mwply);
static void *MWSFD_Malloc(MWPLY mwply, Sint32 size);
static void *mwsfcre_OrgMalloc(MWPLY mwply, Sint32 size);
static void *mwsfcre_UsrMalloc(Sint32 size);
static void mwsfcre_OrgFree(MWPLY mwply, void *ptr);
static void mwsfcre_UsrFree(void *ptr);
static void mwsfcre_AllFree(MWPLY mwply);
static void mwsfcre_IncMallocCnt(MWPLY mwply);
static void mwsfcre_DecMallocCnt(MWPLY mwply);
static Sint32 mwsfcre_GetMallocCnt(MWPLY mwply);

/* Component buffer sizes of a file type, from the creation parameters: the file stream joint ring
 * buffer (nsec seconds of the maximum bit rate, in whole 2048-byte sectors), the system, video and
 * audio input buffers and the ADXT buffers. (PS2 0x19A0D8) */
static void mwsfcre_CalcWorkStmBuf(MWSFD_CRPRM *cprm, Sint32 *sjbsiz, Sint32 *sibsiz,
                                   Sint32 *vibsiz, Sint32 *aibsiz, Sint32 *adxibsiz,
                                   Sint32 *adxwksiz) {
    Sint32 mode = cprm->mode;
    Sint32 nsec = cprm->nsec;
    Sint32 bps = cprm->max_bps;

    if (nsec <= 0) {
        nsec = 1;
    }
    if (mode == MWSFD_FTYPE_MPV) {
        *sjbsiz = nsec * (bps / 8 / 0x800 * 0x800);
        *sibsiz = 0;
        *vibsiz = 0;
        *aibsiz = 0;
        *adxibsiz = 0;
        *adxwksiz = 0;
    } else if (mode == MWSFD_FTYPE_VONLYSFD) {
        *sjbsiz = nsec * (bps / 8 / 0x800 * 0x800);
        *sibsiz = 0;
        *vibsiz = bps / 8 / 0x800 * 0x800 / 2 + 0x800;
        *aibsiz = 0;
        *adxibsiz = 0;
        *adxwksiz = 0;
    } else {
        *sjbsiz = nsec * (bps / 8 / 0x800 * 0x800);
        *sibsiz = 0;
        *vibsiz = bps / 8 / 0x800 * 0x800 / 2 + 0x800;
        *aibsiz = 0x5DCC;
        *adxibsiz = 0x5F0C;
        *adxwksiz = 0xC1C0;
    }
}

/* Maximum picture size and the size of its chroma planes: half the picture, the width rounded up to
 * 32 bytes. (PS2 0x19A1C0) */
static void mwsfcre_CalcFrmRes(MWSFD_CRPRM *cprm, Sint32 *width, Sint32 *height, Sint32 *cwidth,
                               Sint32 *cheight) {
    Sint32 w = cprm->max_width;
    Sint32 h = cprm->max_height;

    *cwidth = (w / 2 + 31) / 32 * 32;
    *cheight = h / 2;
    *width = w;
    *height = h;
}

/* Sizes of the two reference frame buffers and of the decoded frame buffers that come from the
 * component work: none when the user supplied frame buffers. (PS2 0x19A210) */
static void mwsfcre_CalcWorkFrmBuf(MWSFD_CRPRM *cprm, Sint32 *rfbsiz, Sint32 *tabsiz) {
    Sint32 width;
    Sint32 height;
    Sint32 cwidth;
    Sint32 cheight;
    Sint32 nfrm;
    Sint32 fsize;

    if (mwsfdcre_bufnum) {
        *rfbsiz = 0;
        *tabsiz = 0;
    } else {
        nfrm = cprm->nfrm_pool_wk;
        mwsfcre_CalcFrmRes(cprm, &width, &height, &cwidth, &cheight);
        /* the size is the same for every format here, but an invalid one is reported */
        mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
        fsize = SFMPV_FRMSIZE(width, height);
        *rfbsiz = fsize * 2;
        *tabsiz = nfrm * fsize;
    }
}

/* Converts the creation buffer format to the SFD frame buffer format (0 and 3 are planar).
 * (PS2 0x19A310) */
static Sint32 mwsfcre_ConvBufFmtFromMwsfd(Sint32 buffmt) {
    Sint32 fmt;

    switch (buffmt) {
    case 0:
        fmt = 3;
        break;
    case 1:
        fmt = 1;
        break;
    case 2:
        fmt = 2;
        break;
    case 3:
        fmt = 3;
        break;
    default:
        MWSFSVM_Error("E206011: MwsfdCrePrm: illigal buffmt.");
        fmt = 3;
        break;
    }
    return fmt;
}

/* Sizes of the SFD handle work and of a block of unknown use (0x700; the PlayStation 2 release sets
 * 0x100 and 0x600 through two pointers); returns their sum. cprm is not used. (PS2 0x19A360) */
static Sint32 mwsfcre_CalcWorkCtrl(MWSFD_CRPRM *cprm, Sint32 *hnwksiz, Sint32 *xwksiz) {
    *hnwksiz = MWSFD_HNWORK_SIZE;
    *xwksiz = 0x700;
    return *hnwksiz + *xwksiz;
}

/* Size of the file name buffer. (PS2 0x19A390) */
static Sint32 mwsfcre_GetMaxFname(void) {
    return MWSFD_FNAME_SIZE;
}

/* Component work mwsfcre_CreateSfd takes. (PS2 0x19A398) */
Sint32 mwPlyCalcWorkSfd(MWSFD_CRPRM *cprm) {
    Sint32 sjbsiz;
    Sint32 sibsiz;
    Sint32 vibsiz;
    Sint32 aibsiz;
    Sint32 adxibsiz;
    Sint32 adxwksiz;
    Sint32 rfbsiz;
    Sint32 tabsiz;
    Sint32 hnwksiz;
    Sint32 xwksiz;
    Sint32 hnsiz;
    Sint32 ibufsiz;
    Sint32 fnamesiz;

    mwsfcre_CalcWorkStmBuf(cprm, &sjbsiz, &sibsiz, &vibsiz, &aibsiz, &adxibsiz, &adxwksiz);
    mwsfcre_CalcWorkFrmBuf(cprm, &rfbsiz, &tabsiz);
    hnsiz = mwsfcre_CalcWorkCtrl(cprm, &hnwksiz, &xwksiz);
    fnamesiz = mwsfcre_GetMaxFname();
    ibufsiz = sibsiz + vibsiz + aibsiz + 0x20;
    return ibufsiz + sjbsiz + 0x40 + MWSFD_PICUSR_SIZE + rfbsiz + tabsiz + adxibsiz + adxwksiz +
           hnsiz + fnamesiz;
}

/* Work of the frame converter handle plus, for a layout that uses it, the additional-info ring.
 * (PS2 0x19A450) */
static Sint32 mwPlyCalcWorkCompo(MWSFD_CRPRM *cprm) {
    Sint32 size = MWSFSFX_CalcHnWorkSiz(cprm->max_width, cprm->max_height);

    if (MWSFTAG_IsUseAinfSj(cprm) == TRUE) {
        size += MWSFD_AINFSJ_BSIZE;
    }
    return size;
}

/* Total component work a player of the creation parameters needs: the SFD buffers plus the frame
 * converter. The caller allocates this much and passes it back as cprm->work. (PS2 0x19A4A8) */
Sint32 mwPlyCalcWorkCprmSfd(MWSFD_CRPRM *cprm) {
    Sint32 sfdsiz;
    Sint32 sfxsiz;

    if (cprm == NULL) {
        MWSFSVM_Error("E1122613 mwPlyCalcWorkCprmSfd: cprm is NULL.");
        return 0;
    }
    sfdsiz = mwPlyCalcWorkSfd(cprm);
    sfxsiz = mwPlyCalcWorkCompo(cprm);
    return sfdsiz + sfxsiz;
}

/* Makes the players created next use the caller's frame buffers instead of component work. The
 * linker removed it from the game; written after the PlayStation 2 release. (PS2 0x19A508) */
void mwPlySetFrmBuf(Sint32 num, Sint32 size, void **buf) {
    Sint32 i;

    mwsfdcre_bufnum = num;
    mwsfdcre_bufsize = size;
    /* (sic) num is not checked against the 16 entries. */
    for (i = 0; i < num; i++) {
        mwsfdcre_bufptr[i] = buf[i];
    }
}

/* Tells the SFD handle where the stream joint of the play gets its data: the memory buffer of a
 * play from memory (kind 1), the ring buffer of the file stream joint (kind 0), or the supply
 * given with the joint. (PS2 0x19A558) */
void MWSFCRE_SetSupplySj(MWPLY mwply) {
    SFBUF_SUP sup;
    SJ sj = mwply->sji;
    SFD sfd = mwply->sfd;

    if (sj == NULL) {
        return;
    }
    if (sj == mwply->mem_sj) {
        sup.kind = 1;
        sup.sj = sj;
        sup.ofst = (Uint32)mwply->mem_buf;
        sup.size = mwply->mem_size;
        sup.xsize = 0;
        sup.x14 = 0;
    } else if (sj == mwply->file_sj) {
        sup.kind = 0;
        sup.sj = sj;
        sup.ofst = mwply->x1c4;
        sup.size = mwply->flow_nsct;
        sup.xsize = mwply->x1cc;
        sup.x14 = 0;
    } else {
        sup.kind = mwply->sup_kind;
        sup.sj = sj;
        sup.ofst = mwply->sup_ofst;
        sup.size = mwply->sup_size;
        sup.xsize = mwply->sup_xsize;
        sup.x14 = 0;
    }
    if (SFD_SetSupplySj(sfd, &sup) != 0) {
        MWSFLIB_SetErrCode(-0x138);
        MWSFSVM_Error("E20010703B MWSFCRE_SetSupplySj: ");
    }
}

/* Takes the two reference frame buffers: user frame buffers 0 and 1 or two component allocations.
 * Returns 0, or -1 when a buffer is missing. The two sizes are equal here, but both are tested; the
 * PlayStation 2 release has a different size for each. (PS2 0x19A628) */
Sint32 mwsfcre_MallocRfb(MWPLY mwply, MWSFD_CRPRM *cprm, void **rfbbuf) {
    Sint32 ret = 0;
    Sint32 fsize[2];

    fsize[0] = SFMPV_FRMSIZE(cprm->max_width, cprm->max_height);
    fsize[1] = SFMPV_FRMSIZE(cprm->max_width, cprm->max_height);
    if (mwsfdcre_bufnum) {
        if (mwsfdcre_bufnum < 2 || mwsfdcre_bufsize < fsize[0] || mwsfdcre_bufsize < fsize[1]) {
            rfbbuf[0] = NULL;
            rfbbuf[1] = NULL;
            ret = -1;
        } else {
            rfbbuf[0] = mwsfdcre_bufptr[0];
            rfbbuf[1] = mwsfdcre_bufptr[1];
        }
    } else {
        rfbbuf[0] = MWSFD_Malloc(mwply, fsize[0]);
        rfbbuf[1] = MWSFD_Malloc(mwply, fsize[1]);
    }
    if (rfbbuf[0] == NULL || rfbbuf[1] == NULL) {
        ret = -1;
    }
    return ret;
}

/* Takes the decoded frame buffers: user frame buffers 2.. or one component allocation per frame.
 * Returns 0, or -1 when a buffer is missing. (PS2 0x19A738) */
static Sint32 mwsfcre_MallocTab(MWPLY mwply, MWSFD_CRPRM *cprm, void **frmtbl) {
    Sint32 width;
    Sint32 height;
    Sint32 nfrm;
    Sint32 fsize;
    Sint32 ret;
    Sint32 i;

    ret = 0;
    nfrm = cprm->nfrm_pool_wk;
    width = cprm->max_width;
    height = cprm->max_height;
    /* only to report an invalid format, as in mwsfcre_CalcWorkFrmBuf */
    mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
    fsize = SFMPV_FRMSIZE(width, height);
    if (mwsfdcre_bufnum) {
        if (mwsfdcre_bufnum < nfrm + 2 || mwsfdcre_bufsize < fsize) {
            ret = -1;
        } else {
            for (i = 0; i < nfrm; i++) {
                frmtbl[i] = mwsfdcre_bufptr[i + 2];
                if (frmtbl[i] == NULL) {
                    ret = -1;
                }
            }
        }
    } else {
        for (i = 0; i < nfrm; i++) {
            frmtbl[i] = MWSFD_Malloc(mwply, fsize);
            if (frmtbl[i] == NULL) {
                ret = -1;
            }
        }
    }
    return ret;
}

/* Creates the SFD decoder handle of a player: decides the component buffer sizes, takes them from
 * the component work and fills in the creation parameters of the file type. NULL on failure.
 * (PS2 0x19A8A0) */
static SFD mwsfcre_CreateSfd(MWPLY mwply, MWSFD_CRPRM *cprm) {
    Sint32 mode = cprm->mode;
    void *adxibuf_p;
    void *adxwk_p;
    Sint32 nfrm = cprm->nfrm_pool_wk;
    Sint32 width = cprm->max_width;
    Sint32 height = cprm->max_height;
    void *rfbbuf[2];
    void *frmtbl[16];
    SFD_CREPRM crepara;
    void *cwk1;
    void *cwk2;
    Sint32 rfbret;
    Sint32 frmret;
    void *picusr_p;
    void *hnwork_p;
    void *xwork_p;
    void *fname_p;
    Sint32 hnwksiz;
    Sint32 xwksiz;
    Sint32 fnamesiz;
    Sint32 w;
    Sint32 h;
    Sint32 cw;
    Sint32 ch;
    Sint32 fmt;
    SFD sfd;

    mwsfcre_CalcWorkStmBuf(cprm, &sjb, &sib, &vib, &aib, &adxibuf, &adxwk);
    mwsfcre_CalcWorkFrmBuf(cprm, &rfb, &tab);
    mwsfcre_CalcWorkCtrl(cprm, &hnwksiz, &xwksiz);
    fnamesiz = mwsfcre_GetMaxFname();
    cwk1 = MWSFD_Malloc(mwply, sib + vib + aib + 0x20);
    cwk2 = MWSFD_Malloc(mwply, sjb + 0x40);
    rfbret = mwsfcre_MallocRfb(mwply, cprm, rfbbuf);
    frmret = mwsfcre_MallocTab(mwply, cprm, frmtbl);
    if (mwsfcre_IsUseAdxt(mode) == TRUE) {
        adxibuf_p = MWSFD_Malloc(mwply, adxibuf);
        adxwk_p = MWSFD_Malloc(mwply, adxwk);
    } else {
        adxibuf_p = NULL;
        adxwk_p = NULL;
    }
    picusr_p = MWSFD_Malloc(mwply, MWSFD_PICUSR_SIZE);
    hnwork_p = MWSFD_Malloc(mwply, hnwksiz);
    /* the 0x700-byte block is checked below but never stored */
    xwork_p = MWSFD_Malloc(mwply, xwksiz);
    fname_p = MWSFD_Malloc(mwply, fnamesiz);
    if (cwk1 == NULL || cwk2 == NULL || rfbret != 0 || frmret != 0 || picusr_p == NULL ||
        hnwork_p == NULL || fname_p == NULL || xwork_p == NULL) {
        MWSFSVM_Error("E2053002: not enough work");
        mwsfcre_AllFree(mwply);
        return NULL;
    }
    if (mwsfcre_IsUseAdxt(mode) == TRUE) {
        if (adxibuf_p == NULL || adxwk_p == NULL) {
            MWSFSVM_Error("E4041301: not enough work");
            mwsfcre_AllFree(mwply);
            return NULL;
        }
    }
    mwsfd_sisjadr = ((Uint32)cwk2 + 0x3F) & ~0x3F;
    mwsfcre_CalcFrmRes(cprm, &w, &h, &cw, &ch);
    mwsfd_mpvpara.cwidth = cw;
    mwsfd_mpvpara.cheight = ch;
    mwsfd_mpvpara.width = w;
    mwsfd_mpvpara.height = h;
    mwsfd_mpvpara.rfb_base = 0;
    mwsfd_mpvpara.max_width = w;
    mwsfd_mpvpara.max_height = h;
    mwsfd_mpvpara.nfrm = nfrm;
    mwsfd_mpvpara.ta_base = 0;
    mwsfd_adxtpara.buf = adxibuf_p;
    mwsfd_adxtpara.work = adxwk_p;
    switch (mode) {
    case MWSFD_FTYPE_SFD:
        crepara = mwsfd_sfdmps_crepara;
        mwply->x1c4 = mwsfd_sisjadr;
        mwply->flow_nsct = sjb - mwsfd_packsize;
        mwply->x1cc = mwsfd_packsize;
        break;
    case MWSFD_FTYPE_MPV:
        crepara = mwsfd_sfdmpv_crepara;
        mwply->x1c4 = mwsfd_sisjadr;
        mwply->flow_nsct = sjb - 0x800;
        mwply->x1cc = 0x800;
        break;
    case MWSFD_FTYPE_VONLYSFD:
        crepara = mwsfd_vonlysfd_crepara;
        mwply->x1c4 = mwsfd_sisjadr;
        mwply->flow_nsct = sjb - mwsfd_packsize;
        mwply->x1cc = mwsfd_packsize;
        break;
    default:
        /* (sic) For any other type trif_tbl, size[3] to size[6] and x24 stay uninitialised. */
        break;
    }
    crepara.unit = mwsfd_packsize;
    if (sib != 0) {
        sib = sib - sib % mwsfd_packsize;
    }
    fmt = mwsfcre_ConvBufFmtFromMwsfd(cprm->buffmt);
    crepara.adr = (Uint32)cwk1;
    crepara.size[0] = sib;
    crepara.size[1] = vib;
    crepara.size[2] = aib;
    crepara.x2c = nfrm;
    crepara.x30 = width;
    crepara.x34 = height;
    crepara.x38 = fmt;
    crepara.hnwork = hnwork_p;
    crepara.hnwksiz = hnwksiz;
    SFD_SetMpvParaTbl(&mwsfd_mpvpara, rfbbuf, frmtbl);
    switch (mode) {
    case MWSFD_FTYPE_SFD:
        SFD_SetAdxtPara(&mwsfd_adxtpara);
        break;
    case MWSFD_FTYPE_MPV:
    case MWSFD_FTYPE_VONLYSFD:
        break;
    }
    sfd = SFD_Create(&crepara, 0);
    if (sfd == NULL) {
        MWSFLIB_SetErrCode(-0x131);
        MWSFSVM_Error("E20010703C mwPlyCreateSofdec: create error");
        return NULL;
    }
    if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
        MWSFLIB_SetErrCode(-0x12F);
        MWSFSVM_Error("E20010703D mwPlyCreateSofdec: set errcb");
        return NULL;
    }
    mwply->fname = fname_p;
    mwply->fname_siz = fnamesiz;
    mwsfcre_SetupInnerPicUsrBuf(mwply, picusr_p, MWSFD_PICUSR_SIZE, MWSFD_PICUSR_UNIT);
    mwply->frmapi = 0;
    return sfd;
}

/* Whether the file type has an ADXT audio decoder. The meaning of the types 0, 4 and 5 is unknown.
 * The default covers 0, 1 and 5 too; that they are listed follows from the code: the PlayStation 2
 * release has a jump table for 0..5, and here the type is compared with 4, the one that is not
 * listed, before it is tested for 2 and 3 (0x804059BC and 0x80405ED4). (PS2 0x19AFF8) */
static Bool mwsfcre_IsUseAdxt(Sint32 ftype) {
    switch (ftype) {
    case MWSFD_FTYPE_MPV:
    case MWSFD_FTYPE_VONLYSFD:
        return FALSE;
    case 0:
    case MWSFD_FTYPE_SFD:
    case 5:
    default:
        return TRUE;
    }
}

/* Makes a block of component work the player's picture user data buffer. (PS2 0x19B030) */
static void mwsfcre_SetupInnerPicUsrBuf(MWPLY mwply, void *buf, Sint32 bsize, Sint32 usize) {
    MWSFD_PICUSR *picusr = &mwply->picusr;

    picusr->buf = buf;
    picusr->bsize = bsize;
    picusr->usize = usize;
    mwply->picusr_ptr = picusr;
}

/* Gives the SFD handle the player's picture user data buffer (at creation, and again in
 * MWSFCRE_ResetSfdHn). (PS2 0x19B048) */
static void mwsfcre_AttachPicUsrBuf(MWPLY mwply) {
    MWSFD_PICUSR *picusr;
    Uint8 *buf;
    Sint32 usize;
    Sint32 nfrm;

    picusr = mwply->picusr_ptr;
    if (picusr == NULL) {
        MWSFSVM_Error("E02120501: Internal Error: mwsfcre_AttachPicUsrBuf().");
        return;
    }
    nfrm = mwply->prm.nfrm_pool_wk;
    usize = picusr->usize;
    buf = picusr->buf;
    if (picusr->bsize < (nfrm + 3) * usize) {
        MWSFSVM_Error("E02120502: mwsfcre_AttachPicUsrBuf(): usrdatbuf is short.");
        return;
    }
    if (MWSFD_GetUsePicUsr() == 1) {
        SFD_SetPicUsrBuf(mwply->sfd, buf, nfrm + 3, usize);
    }
}

/* Makes the caller's buffer the picture user data buffer, or the player's own again for NULL. The
 * linker removed it from the game except for its error text; written after the PlayStation 2
 * release, with the buffer count of mwsfcre_AttachPicUsrBuf (that release has one more).
 * (PS2 0x19B130) */
void mwPlyAttachPicUsrBuf(MWPLY mwply, void *buf, Sint32 bsize, Sint32 usize) {
    MWSFD_PICUSR *picusr = &mwply->user_picusr;

    if (buf == NULL) {
        picusr->buf = NULL;
        picusr->bsize = 0;
        picusr->usize = 0;
        mwply->picusr_ptr = &mwply->picusr;
    } else {
        if (bsize < (mwply->prm.nfrm_pool_wk + 3) * usize) {
            MWSFSVM_Error("E02120503: mwPlyAttachPicUsrBuf(): bufsize is short.");
            return;
        }
        picusr->buf = buf;
        picusr->bsize = bsize;
        picusr->usize = usize;
        mwply->picusr_ptr = picusr;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
}

/* Destroys the SFD handle. (PS2 0x19B1A8) */
static void MWSFCRE_DestroySfd(SFD sfd) {
    if (SFD_Destroy(sfd) != 0) {
        MWSFLIB_SetErrCode(-0x132);
        MWSFSVM_Error("E20010703E MWSFCRE_DestroySfd: ");
    }
}

/* Sets the conditions of a new SFD handle. Three of them (0x2D, 0x2C and 0x2A) take the library's
 * frame pool size scaled by its x08 setting and by 1000, rounded to the nearest integer. cprm is
 * not used. (PS2 0x19B1F0) */
static void MWSFCRE_SetCondSfd(MWPLY mwply, MWSFD_CRPRM *cprm, Sint32 x08, Sint32 npool) {
    SFD sfd = mwply->sfd;
    Float32 ftime;
    Sint32 itime;
    Sint32 cond;

    SFD_SetCond(sfd, 8, 0);
    SFD_SetCond(sfd, 1, 1);
    SFD_SetCond(sfd, 0, 0);
    SFD_SetCond(sfd, 0x17, 4);
    ftime = (Float32)(x08 * npool * 1000) + 0.5f;
    itime = (Sint32)ftime;
    cond = ((Float32)itime > ftime) ? itime - 1 : itime;
    SFD_SetCond(sfd, 0x2D, cond);
    SFD_SetCond(sfd, 0x2C, cond);
    SFD_SetCond(sfd, 0x2A, cond);
    SFD_SetCond(sfd, 0xF, 2);
    SFD_SetCond(sfd, 0x33, 0);
    SFD_SetCond(sfd, 0xE, 0);
    SFD_SetCond(sfd, 0x1C, 0);
    SFD_SetMpvCond(sfd, 5, 0);
}

/* Stops the SFD handle, installs the player's error function in it again and gives it the
 * picture user data buffer again, for a new play; 0, or -1 when that fails. (PS2 0x19B340) */
Sint32 MWSFCRE_ResetSfdHn(MWPLY mwply) {
    SFD sfd;

    sfd = mwply->sfd;
    mwply->sfd = NULL;
    if (SFD_Stop(sfd) != 0) {
        /* (sic) The player is left without its SFD handle. */
        MWSFSVM_Error("E0203261: MWSFCRE_ResetSfdHn: SFD_Stop() failed.");
        return -1;
    }
    mwply->sfd = sfd;
    if (SFD_SetErrFn(sfd, MWSFLIB_SfdErrFunc, mwply) != 0) {
        MWSFLIB_SetErrCode(-0x12F);
        MWSFSVM_Error("E0203262: MWSFCRE_ResetSfdHn: SFD_SetErrFn() failed.");
        return -1;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
    return 0;
}

/* Creates the stream joint of the file stream on its ring buffer. (PS2 0x19B3D8) */
static SJ mwsfcre_CreateSj(MWPLY mwply) {
    return SJRBF_Create((void *)mwply->x1c4, mwply->flow_nsct, mwply->x1cc);
}

/* Creates a player handle from the creation parameters: takes one of the eight MWPLY slots, builds
 * the SFD decoder (mwsfcre_CreateSfd) with the buffers of the file type, sets its conditions,
 * creates the file and memory stream joints, the stream controller and load scheduler that feed the
 * file joint, the frame converter and the additional-info joint, and installs the Sofdec header
 * callback. Returns NULL with an error message on any failure. (PS2 0x19B400) */
MWPLY mwPlyCreateSofdec(MWSFD_CRPRM *cprm) {
    MWSFD_LIBWORK *lw;
    MWPLY mwply;
    SFD sfd;
    Sint32 sibsiz;
    Sint32 vibsiz;
    Sint32 aibsiz;
    Sint32 sjbsiz;
    Sint32 adxibsiz;
    Sint32 adxwksiz;
    Sint32 i;
    SFX_OBJ *sfx;

    if (cprm == NULL) {
        MWSFSVM_Error("E1122612 mwPlyCreateSofdec : cprm is NULL.");
        return NULL;
    }
    if (mwsfcre_IsOkCprm(cprm) != TRUE) {
        return NULL;
    }
    lw = MWSFLIB_GetLibWorkPtr();
    for (i = 0; i < MWSFD_MAX_HN; i++) {
        mwply = &lw->hn[i];
        if (mwply->used != 1) {
            break;
        }
    }
    if (i == MWSFD_MAX_HN) {
        MWSFLIB_SetErrCode(-0xB);
        MWSFSVM_Error(
            "E4061801 mwPlyCreateSofdec: Number of MWPLY handles exceeds its maximum number.");
        return NULL;
    }
    if (mwsfcre_IsOkUsrMalloc(cprm) == -1) {
        MWSFSVM_Error("E2053006 mwPlyCreateSofdec: Didn't set malloc/free func.");
        return NULL;
    }
    /* the original tests the slot again here although the loop above always set it */
    if (mwply != NULL) {
        memset(mwply, 0, sizeof(MWPLY_OBJ));
    }
    mwsfcre_InitMemMng(mwply, cprm);
    mwply->prm = *cprm;
    sfd = mwsfcre_CreateSfd(mwply, cprm);
    mwply->sfd = sfd;
    if (mwply->sfd == NULL) {
        MWSFSVM_Error("E2012 mwPlyCreate:can't create SFD");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwsfcre_AttachPicUsrBuf(mwply);
    mwsfcre_CalcWorkStmBuf(cprm, &sjbsiz, &sibsiz, &vibsiz, &aibsiz, &adxibsiz, &adxwksiz);
    MWSFCRE_SetCondSfd(mwply, cprm, lw->x08, lw->nfrm_pool);
    mwply->file_sj = mwsfcre_CreateSj(mwply);
    if (mwply->file_sj == NULL) {
        MWSFSVM_Error("E2013 mwPlyCreate:can't create SJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->mem_sj = SJMEM_Create(NULL, 0);
    if (mwply->mem_sj == NULL) {
        MWSFSVM_Error("E2020 mwPlyCreate:can't create SJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->x58 = sjbsiz;
    mwply->x38 = 1;
    mwply->dec_svr_flg = 0;
    mwply->stat = MWSFD_STAT_STOP;
    mwply->compo_fix = cprm->compo;
    mwply->compo = cprm->compo;
    if (SFD_GetTrHn(sfd, SFADXT_TR, &mwply->x44) != 0) {
        mwply->x44 = NULL;
    }
    mwply->x6c = 1;
    mwply->linkstm = 0;
    mwply->linkstm_req = 0;
    mwply->pause_flg = 0;
    mwply->x73 = 0;
    mwply->sleep_bdr = 0;
    MWSFSVR_SetHnMwplySvrFlg(mwply, 0);
    MWSFSVR_SetHnSfdSvrFlg(mwply, 0);
    mwply->noskip = 1;
    mwply->nskipdisp = 0;
    mwply->stm = MWSTM_Create(mwply->file_sj);
    if (mwply->stm == NULL) {
        mwSfdDestroy(mwply);
        return NULL;
    }
    MWSFPLY_SetFlowLimit(mwply);
    mwply->lsc = LSC_Create(mwply->file_sj);
    mwply->x74 = 0;
    LSC_SetStmHndl(mwply->lsc, mwply->stm);
    if (mwsfcre_MallocCompoWork(mwply) == -1) {
        mwSfdDestroy(mwply);
        return NULL;
    }
    sfx = MWSFSFX_Create(mwply->sfx_wk, mwply->sfx_wksiz, cprm->max_width, cprm->max_height);
    if (sfx == NULL) {
        MWSFSVM_Error("E201185: can't create SfxHn");
        mwSfdDestroy(mwply);
        return NULL;
    }
    mwply->sfx = sfx;
    MWSFSFX_SetCompoMode(mwply, mwply->prm.compo);
    mwply->ainf_sj = MWSFTAG_CreateAinfSj(mwply);
    if (MWSFTAG_SetAinfSj(mwply) != 0) {
        MWSFSVM_Error("E201212 mwPlyCreate: can't set AddInfSJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    MWSFTAG_InitTagInf(mwply);
    MWSFFRM_InitSfhInfTable(mwply);
    MWSFFRM_SetShfCbFn(mwply);
    mwply->used = 1;
    return mwply;
}

/* -1 when the component work has to come from the library callbacks and one is not registered.
 * (PS2 0x19B788) */
static Sint32 mwsfcre_IsOkUsrMalloc(MWSFD_CRPRM *cprm) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    Sint32 ret = 0;

    if (cprm->work == NULL) {
        if (lw->malloc_fn == NULL) {
            ret = -1;
        }
        if (lw->free_fn == NULL) {
            ret = -1;
        }
    }
    return ret;
}

/* Starts the component allocator on the caller's work (MWSFD_CRPRM.work / wksize): nothing used, no
 * blocks recorded. (PS2 0x19B7D8) */
static void mwsfcre_InitMemMng(MWPLY mwply, MWSFD_CRPRM *cprm) {
    MWSFD_CWK *cwk = &mwply->cwk;
    Sint32 i;

    cwk->buf = cprm->work;
    cwk->size = cprm->wksize;
    cwk->ptr = cprm->work;
    cwk->used = 0;
    mwply->cwk_cnt = 0;
    for (i = 0; i < MWSFD_CWK_NUM; i++) {
        mwply->cwk_tbl[i] = NULL;
    }
}

/* Checks the creation parameters: only the frame buffer formats 0 (default) and 3 (planar YCC
 * 4:2:0) are accepted, and the frame pool is limited to 14 frames. (PS2 0x19B830) */
static Bool mwsfcre_IsOkCprm(MWSFD_CRPRM *cprm) {
    Bool ret = TRUE;

    if (cprm->buffmt != 0 && cprm->buffmt != 3) {
        MWSFSVM_Error("E3012102: Buffer format is invalid.");
        ret = FALSE;
    }
    if (cprm->nfrm_pool_wk > 14) {
        MWSFSVM_Error("E4110901: Number of frame pool exceeds 14.");
        ret = FALSE;
    }
    return ret;
}

/* Takes the work of the frame converter handle and, for a layout that uses it, the buffer of the
 * additional-info stream joint; -1 when the component work is too short. (PS2 0x19B8B8) */
Sint32 mwsfcre_MallocCompoWork(MWPLY mwply) {
    MWSFD_CRPRM *prm = &mwply->prm;
    Sint32 size;
    void *wk;

    size = MWSFSFX_CalcHnWorkSiz(prm->max_width, prm->max_height);
    wk = MWSFD_Malloc(mwply, size);
    if (wk == NULL) {
        MWSFSVM_Error("E2053003: not enough work: sfx_wk");
        mwsfcre_AllFree(mwply);
        return -1;
    }
    mwply->sfx_wk = wk;
    mwply->sfx_wksiz = size;
    if (MWSFTAG_IsUseAinfSj(prm) == TRUE) {
        wk = MWSFD_Malloc(mwply, MWSFD_AINFSJ_BSIZE);
        if (wk == NULL) {
            MWSFSVM_Error("E2053004: not enough work: ainfsj_buf");
            mwsfcre_AllFree(mwply);
            return -1;
        }
        mwply->ainf_buf = wk;
        mwply->ainf_bsize = MWSFD_AINFSJ_BSIZE;
    } else {
        mwply->ainf_buf = NULL;
        mwply->ainf_bsize = 0;
    }
    return 0;
}

/* Destroys the player. (PS2 0x19B980)
 *
 * Matching workaround: void * handle parameter with a typed local. In each of the seven expansions
 * in mwPlyCreateSofdec the original copies the handle to a second register (mr r30,r29), which the
 * conversion to the handle type gives; with an MWPLY parameter the copies are missing. Revisit when
 * the original declaration is known. */
void mwSfdDestroy(void *hn) {
    MWPLY mwply = hn;

    mwsfcre_DestroyPly(mwply);
}

/* Destroys the parts of the player: the decoder, the converter, the load scheduler, the stream
 * controller and the stream joints, then returns the component work and clears the handle.
 * (PS2 0x19B998) */
static void mwsfcre_DestroyPly(MWPLY mwply) {
    if (mwply == NULL) {
        return;
    }
    mwSfdStopDec(mwply);
    mwply->used = 0;
    MWSFTAG_DestroyAinfSj(mwply);
    if (mwply->sfx != NULL) {
        MWSFSFX_Destroy(mwply->sfx);
    }
    if (mwply->lsc != NULL) {
        LSC_Destroy(mwply->lsc);
    }
    if (mwply->stm != NULL) {
        MWSTM_Destroy(mwply->stm);
    }
    if (mwply->file_sj != NULL) {
        SJ_Destroy(mwply->file_sj);
    }
    if (mwply->mem_sj != NULL) {
        SJ_Destroy(mwply->mem_sj);
    }
    if (mwply->sfd != NULL) {
        MWSFCRE_DestroySfd(mwply->sfd);
    }
    MWSST_Destroy(&mwply->sst);
    mwsfcre_AllFree(mwply);
    if (mwsfcre_GetMallocCnt(mwply) != 0) {
        MWSFSVM_Error("E2053005: forgot free.");
    }
    memset(mwply, 0, sizeof(MWPLY_OBJ));
    mwply->used = 0;
}

/* Matching workaround: stand-in for mwPlyGetHdrInf, which the linker removed from the game. Only
 * its two error texts remain in the original, between the component work allocator's text and the
 * destruction text. The PlayStation 2 release has the whole function, but two functions it calls to
 * analyse the stream (0x1A8210 and 0x19CF18; SFD_AnalyCreInf and MWSFFRM_AnalyTotalFrmNum in the
 * Resident Evil 4 version) are not in this game, and their records are not recovered. Revisit when
 * they are. (PS2 0x19BBC8) */
static void mwsfdcre_StrippedGetHdrInf(void) {
    MWSFSVM_Error("E204161: mwPlyGetHdrInf(): NULL pointer");
    MWSFSVM_Error("E204162: mwPlyGetHdrInf(): bufsize error");
}

/* Takes size bytes of component work: from the user work when one was given, else through the
 * library's allocator callback. Every block is remembered so that it can be given back.
 * (PS2 0x19BE98) */
static void *MWSFD_Malloc(MWPLY mwply, Sint32 size) {
    void *ptr;

    if (mwply->cwk_cnt >= MWSFD_CWK_NUM) {
        MWSFSVM_Error("E2053001 MWSFD_Malloc: cnt over.");
        return NULL;
    }
    if (size < 0) {
        return NULL;
    }
    if (mwply->cwk.buf != NULL) {
        ptr = mwsfcre_OrgMalloc(mwply, size);
    } else {
        ptr = mwsfcre_UsrMalloc(size);
    }
    if (ptr != NULL) {
        mwply->cwk_tbl[mwply->cwk_cnt] = ptr;
        mwsfcre_IncMallocCnt(mwply);
    }
    return ptr;
}

/* Takes size bytes of the user work, NULL when it is used up. (PS2 0x19BF38) */
static void *mwsfcre_OrgMalloc(MWPLY mwply, Sint32 size) {
    MWSFD_CWK *cwk = &mwply->cwk;
    void *ptr;

    if (cwk->used + size > cwk->size) {
        ptr = NULL;
    } else {
        ptr = cwk->ptr;
        cwk->ptr += size;
        cwk->used += size;
    }
    return ptr;
}

/* Takes size bytes through the allocator callback. (PS2 0x19BF70) */
static void *mwsfcre_UsrMalloc(Sint32 size) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();

    return lw->malloc_fn(lw->mem_obj, size);
}

/* Gives back one block of component work. (PS2 0x19BFA8) */
static void MWSFD_Free(MWPLY mwply, void *ptr) {
    if (mwply->cwk.buf != NULL) {
        mwsfcre_OrgFree(mwply, ptr);
    } else {
        mwsfcre_UsrFree(ptr);
    }
    mwsfcre_DecMallocCnt(mwply);
}

/* A block of the user work: nothing to free. (PS2 0x19BFF8) */
static void mwsfcre_OrgFree(MWPLY mwply, void *ptr) {}

/* Gives a block back through the release callback. (PS2 0x19C000) */
static void mwsfcre_UsrFree(void *ptr) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();

    lw->free_fn(lw->mem_obj, ptr);
}

/* Gives back every block of component work the player holds, the last one first. (PS2 0x19C038) */
static void mwsfcre_AllFree(MWPLY mwply) {
    Sint32 i;
    void *ptr;

    for (i = 0; i < MWSFD_CWK_NUM; i++) {
        ptr = mwply->cwk_tbl[MWSFD_CWK_NUM - 1 - i];
        if (ptr != NULL) {
            MWSFD_Free(mwply, ptr);
            mwply->cwk_tbl[MWSFD_CWK_NUM - 1 - i] = NULL;
        }
    }
}

/* The number of blocks the player holds. (PS2 0x19C098, 0x19C0A8 and 0x19C0B8) */
static void mwsfcre_IncMallocCnt(MWPLY mwply) {
    mwply->cwk_cnt++;
}

static void mwsfcre_DecMallocCnt(MWPLY mwply) {
    mwply->cwk_cnt--;
}

static Sint32 mwsfcre_GetMallocCnt(MWPLY mwply) {
    return mwply->cwk_cnt;
}
