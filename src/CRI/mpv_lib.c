/* CRI MPV (mpv_lib.c, MPV/GC Ver.1.958): starts the library in the user's work, which has the
 * handles and behind them the tables that all handles share, and makes, destroys and sets handles.
 * When the locked cache is on (HID2), the handles and the tables are put into it. */
#include <stddef.h>
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/dct.h"
#include "CRI/mpv.h"
#include "CRI/uty.h"
#include "layout_check.h"

#define MPVLIB_COND_NUM 16
#define MPVLIB_COND_GUARD 0x5A5A5A5A /* last entry of the default condition table */

/* handle states */
#define MPVLIB_STAT_STOP 1
#define MPVLIB_STAT_READY 2

/* HID2 locked cache enable */
#define MPVLIB_HID2_LCE 0x10000000

/* Handles are laid out a whole number of 32-byte cache lines apart. */
#define MPVLIB_HN_SIZE ((sizeof(MPV_OBJ) + 0x1F) & ~0x1F)
#define MPVLIB_NEXT_HN(hn) ((MPV_OBJ *)((Uint8 *)(hn) + MPVLIB_HN_SIZE))

/* space between the last handle and the shared table area */
#define MPVLIB_IXA_GAP 0x3A0

#define MPVLIB_IXA_SIZE sizeof(MPV_IXA)

/* library work */
typedef struct {
    Sint32 cond[MPVLIB_COND_NUM + 1]; /* 0x00 default conditions (copy of mpvlib_cond_dfl) */
    Sint32 use_lc_work;               /* 0x44 (not read by this version) */
    Uint32 hid2;                      /* 0x48 HID2 at init (MPVLIB_HID2_LCE cleared if unused) */
    void *hn_end;                     /* 0x4C */
    MPV_IXA *ixa;                     /* 0x50 */
    Sint32 nhn;                       /* 0x54 */
    MPV_OBJ *hn;                      /* 0x58 */
} MPVLIB_WORK;

CHECK_SIZEOF(MPVLIB_WORK, 0x5C);

const Char8 MPVLIB_version_str[] =
    "\nCRI MPV/GC Ver.1.958 Build:Feb 28 2005 19:36:10\n\0Append: MW2407 GC20Apr2004Patch2\n";

static const Sint32 mpvlib_cond_dfl[MPVLIB_COND_NUM + 1] = {
    0,                     /* 0 */
    1,                     /* MPV_COND_ERR_RECOVER */
    1,                     /* 2 */
    0,                     /* MPV_COND_FAST_HALFPEL */
    0,                     /* MPV_COND_IPIC_ONLY */
    0,                     /* MPV_COND_ADJUST_Y16 */
    MPV_BUFFMT_PLN_YCC420, /* MPV_COND_BUFFMT */
    0x7FFFFFFF,            /* MPV_COND_MBCB_INTERVAL */
    (Sint32)MPV_MbCbFn,    /* MPV_COND_MBCB_FN */
    0,                     /* MPV_COND_MBCB_OBJ */
    0,                     /* 10 */
    0,                     /* 11 */
    0,                     /* 12 */
    0,                     /* 13 */
    0,                     /* 14 */
    0,                     /* 15 */
    MPVLIB_COND_GUARD,
};

const Sint32 mpvlib_siz_mpvwork = sizeof(MPVLIB_WORK);

const Sint32 mpvlib_siz_mpvobj = sizeof(MPV_OBJ);

const Sint32 mpvlib_siz_mpvixa = MPVLIB_IXA_SIZE;

Sint32 mpvlib_use_lc = 0;
static const Char8 *cri_verstr_ptr;
static MPVLIB_WORK mpvlib_libwork;
Sint32 mpvlib_iix;
Sint32 mpvlib_oix;
static MPV_OBJ *mpvlib_mpvobj;
Uint8 *mpv_clip_0_255_base;
Uint8 mpv_clip_0_255_tbl[0x400];

static Sint32 mpvlib_ChkFatal(void);
static void mpvlib_ChkCacheMode(void);
static void mpvlib_InitClip(Uint8 *clip);
static void mpvlib_InitClip0255(void);
static void mpvlib_InitObjTbl(void);
static void mpvlib_InitObj(MPV_OBJ *mpv);
static void mpvlib_InitUseLib(MPV_IXA *ixa);
static void mpvlib_InitWork(Sint32 nhn, void *work);
static void mpvlib_InitPicAtr(MPV_PICATR *atr);
static MPV_OBJ *mpvlib_SearchFreeHn(void);
static MPV_OBJ *mpvlib_InitHn(MPV_OBJ *mpv);
static void mpvlib_AllocLc(void *adr, Sint32 size);
static void mpvlib_FreeLc(void *adr, Sint32 size);
static void mpvlib_SetCondAll(Sint32 id, Sint32 val);

/* (PS2 0x198A60) */
const Char8 *MPV_GetVersionStr(void) {
    return MPVLIB_version_str;
}

/* Starts the library in a work area with room for nhn handles. Never returns when mpvlib_ChkFatal
 * finds an error; no check gives the code for which it would. */
Sint32 MPV_Init(Sint32 nhn, void *work) {
    MPV_IXA *ixa;
    Sint32 ret;

    cri_verstr_ptr = MPV_GetVersionStr();
    ret = mpvlib_ChkFatal();
    if (ret != 0) {
        if (ret == 0xFF03FF05) {
            return ret;
        }
        for (;;) {
        }
    }
    mpvlib_ChkCacheMode();
    mpvlib_InitWork(nhn, work);
    ixa = mpvlib_libwork.ixa;
    MPVERR_Init();
    MPVHDEC_Init();
    MPVFRM_Init();
    MPVVLC_Init(ixa->vlc, ixa);
    MPVBDEC_Init(ixa);
    MPVUMC_Init();
    MPVCMC_Init();
    mpvlib_InitClip(ixa->clip);
    mpvlib_InitObjTbl();
    mpvlib_InitUseLib(ixa);
    MPVM2V_Init();
    return 0;
}

/* Checks the build: the alignment and the size of the handle, the size of the tables for the
 * variable-length codes, the length of the default conditions, the versions of the files, and the
 * byte order. (PS2 0x198BE0) */
static Sint32 mpvlib_ChkFatal(void) {
    static const Uint32 test_wrok = 0x01020304;
    Sint32 ofs_mcbuf = offsetof(MPV_OBJ, mcbuf);
    Sint32 siz_obj = MPVLIB_HN_SIZE;

    /* the IDCT output buffer must start on a cache line */
    if ((ofs_mcbuf & 0x1F) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03FF06);
    }
    if (MPVVLC_IsVlcSizErr() != 0) {
        return MPVERR_SetCode(NULL, 0xFF03FF03);
    }
    if ((Uint32)siz_obj > 0x2000) {
        return MPVERR_SetCode(NULL, 0xFF03FF01);
    }
    if (mpvlib_cond_dfl[MPVLIB_COND_NUM] != MPVLIB_COND_GUARD) {
        return MPVERR_SetCode(NULL, 0xFF03FF02);
    }
    if (MPVDEC_CheckVersion("1.958", sizeof(MPV_OBJ), sizeof(MPV_PICATR)) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03FF07);
    }
    /* never returns on a machine with the other byte order */
    if (*(const Uint8 *)&test_wrok != 1) {
        for (;;) {
            ((void (*)(void))-1)();
        }
    }
    return 0;
}

/* Notes whether the locked cache is on. (PS2 0x198C58) */
static void mpvlib_ChkCacheMode(void) {
    Uint32 hid2;

    /* HID2 is SPR 920; written as HID2 the mfspr assembles to a different word (1 word differs). */
    // clang-format off
    asm {
        mfspr r0, 920
        stw r0, hid2
    }
    // clang-format on
    if (mpvlib_use_lc == 0) {
        hid2 &= ~MPVLIB_HID2_LCE;
    }
    mpvlib_libwork.hid2 = hid2;
}

/* The next two mark an address when their flag is set, which nothing does. The names and the bit
 * fit the index mode of the Dreamcast's caches (IIX and OIX): bit 25 of an address selects one half
 * of the cache there. (PS2 0x198C68) */
Uint32 MPVLIB_ConvIix(Uint32 adr) {
    if (mpvlib_iix != 0) {
        adr |= 0x02000000;
    }
    return adr;
}

/* (PS2 0x198C88) */
Uint32 MPVLIB_ConvOix(Uint32 adr) {
    if (mpvlib_oix != 0) {
        adr |= 0x02000000;
    }
    return adr;
}

/* (PS2 0x198CC0) */
static void mpvlib_InitClip(Uint8 *clip) {
    mpvlib_InitClip0255();
    if (clip != NULL) {
        UTY_MemcpyDword((Uint32 *)clip, (Uint32 *)mpv_clip_0_255_tbl, 0x100);
        mpv_clip_0_255_base = &clip[0x180];
    }
}

/* The table cuts a value from -0x180 to 0x27F down to the range of a byte. (PS2 0x198D10) */
static void mpvlib_InitClip0255(void) {
    Uint8 *p;
    Sint32 i;

    p = mpv_clip_0_255_tbl;
    for (i = 0; i < 0x180; i++) {
        *p++ = 0;
    }
    for (i = 0; i < 0x100; i++) {
        *p++ = i;
    }
    for (i = 0; i < 0x180; i++) {
        *p++ = 0xFF;
    }
    mpv_clip_0_255_base = &mpv_clip_0_255_tbl[0x180];
}

/* (PS2 0x198D98) */
static void mpvlib_InitObjTbl(void) {
    Sint32 nhn = mpvlib_libwork.nhn;
    MPV_OBJ *hn = mpvlib_libwork.hn;
    Sint32 i;

    for (i = 0; i < nhn; i++) {
        hn->stat = MPVLIB_STAT_STOP;
        hn = MPVLIB_NEXT_HN(hn);
    }
}

/* Sets what points into the tables and into the handle itself. (PS2 0x198DE0) */
static void mpvlib_InitObj(MPV_OBJ *mpv) {
    MPV_IXA *ixa = mpvlib_libwork.ixa;

    mpv->rl_8 = mpvvlc_run_level_8;
    mpv->rl_4 = mpvvlc_run_level_4 - 8;
    mpv->rl_2 = mpvvlc_run_level_2 - 16;
    mpv->rl_1 = mpvvlc_run_level_1 - 16;
    mpv->rl_0a = mpvvlc_run_level_0a;
    mpv->rl_0b = mpvvlc_run_level_0b;
    mpv->rl_0c = mpvvlc_run_level_0c;
    mpv->group_tbl_p = ixa->group_tbl;
    mpv->rl_p = ixa->rl;
    mpv->zigzag_tbl = ixa->zigzag;
    mpv->bitmsk_tbl = ixa->bitmsk;
    mpv->scale_tbl = ixa->scale;
    mpv->clip_base = mpv_clip_0_255_base;
    mpv->mc.wk.clip = mpv->clip_base;
    mpv->mc.wk.buf0 = mpv->mcbuf[0];
    mpv->mc.wk.work = mpv->work;
    mpv->mc.wk.work2 = mpv->mc.wk.work + 0x180;
    mpv->tbl36c[0] = mpv->mcbuf[2];
    mpv->tbl36c[1] = mpv->mcbuf[3];
    mpv->tbl36c[2] = mpv->mcbuf[4];
    mpv->tbl36c[3] = mpv->mcbuf[5];
    mpv->tbl36c[4] = mpv->mcbuf[0];
    mpv->tbl36c[5] = mpv->mcbuf[1];
    mpv->x2e4 = DCT_FsriTrans6Blk;
    mpv->x2e8 = DCT_FsriTransCbp;
}

/* (PS2 0x198E18) */
static void mpvlib_InitUseLib(MPV_IXA *ixa) {
    DCT_FsriInit();
    DCT_FsriInitScaleTbl(ixa->scale);
}

/* Divides the work area into the handles and the tables behind them. (PS2 0x198E20) */
static void mpvlib_InitWork(Sint32 nhn, void *work) {
    MPV_OBJ *hn;
    Uint8 *hn_end;
    MPV_IXA *ixa;

    hn = (MPV_OBJ *)(((Uint32)work + 0x1F) & ~0x1F);
    UTY_MemsetDword(hn, 0, (Uint32)(nhn * 0x2000 + 0x2000) / 4);
    hn_end = (Uint8 *)hn + nhn * MPVLIB_HN_SIZE;
    ixa = (MPV_IXA *)(hn_end + MPVLIB_IXA_GAP);
    mpvlib_AllocLc(ixa, MPVLIB_IXA_SIZE);
    UTY_MemcpyDword((Uint32 *)mpvlib_libwork.cond, (Uint32 *)mpvlib_cond_dfl, MPVLIB_COND_NUM);
    mpvlib_libwork.hn_end = hn_end;
    mpvlib_libwork.ixa = ixa;
    mpvlib_libwork.nhn = nhn;
    mpvlib_libwork.hn = hn;
}

/* Cleared picture attributes. */
static void mpvlib_InitPicAtr(MPV_PICATR *atr) {
    memset(atr, 0, 4);
    atr->width = 0;
    atr->height = 0;
    atr->mb_width = 0;
    atr->mb_height = 0;
    atr->frame_rate = 0;
    atr->temp_ref = 0;
    atr->pic_type = 0;
    atr->tc_drop = 0;
    atr->tc_hour = 0;
    atr->tc_min = 0;
    atr->tc_sec = 0;
    atr->tc_pic = 0;
    atr->ngop = 0;
    atr->nseq = 0;
    atr->picture_structure = MPV_PSTRUCT_FRAME;
    atr->chroma_format = 1;
    atr->chromapos_h = 1;
    atr->chromapos_v = 1;
    atr->bit_rate = 0;
    atr->vbv_buffer_size = 0;
    atr->display_horizontal_size = -1;
    atr->display_vertical_size = -1;
    atr->rptfld = 0;
    atr->progressive_frame = -1;
    atr->top_field_first = -1;
    atr->repeat_first_field = -1;
    atr->second_field = 0;
    atr->aspect_ratio_information = 1;
    atr->constrained_parameters_flag = 0;
    atr->frame_rate_extension_n = 0;
    atr->frame_rate_extension_d = 0;
    atr->profile_and_level_indication = 0xFF;
    atr->progressive_sequence = -1;
    atr->low_delay = -1;
    atr->video_format = -1;
    atr->colour_description = 0;
    atr->colour_primaries = 0xFF;
    atr->transfer_characteristics = 0xFF;
    atr->matrix_coefficients = 0xFF;
    atr->disp_order = 0;
}

void MPV_Finish(void) {
    MPVUMC_Finish();
    MPVM2V_Finish();
    mpvlib_FreeLc(mpvlib_libwork.ixa, MPVLIB_IXA_SIZE);
}

MPV MPV_Create(void) {
    MPV_OBJ *mpv;

    mpv = mpvlib_SearchFreeHn();
    if (mpv == NULL) {
        return NULL;
    }
    mpvlib_AllocLc(mpv, MPVLIB_HN_SIZE);
    mpv = mpvlib_InitHn(mpv);
    mpv->m2v = MPVM2V_Create(mpv);
    return mpv;
}

/* first unused handle */
static MPV_OBJ *mpvlib_SearchFreeHn(void) {
    Sint32 nhn;
    MPV_OBJ *hn;
    Sint32 i;

    nhn = mpvlib_libwork.nhn;
    hn = mpvlib_libwork.hn;
    for (i = 0; i < nhn; i++) {
        if (hn->stat == MPVLIB_STAT_STOP) {
            return hn;
        }
        hn = MPVLIB_NEXT_HN(hn);
    }
    return NULL;
}

static MPV_OBJ *mpvlib_InitHn(MPV_OBJ *mpv) {
    Sint32 i;
    DCT_PA *pa;

    mpvlib_InitObj(mpv);
    mpv->x18c = 0;
    UTY_MemcpyDword((Uint32 *)mpv->cond, (Uint32 *)mpvlib_libwork.cond, MPVLIB_COND_NUM);
    MPVERR_InitErrInf(&mpv->errinf);
    MPVCMC_InitObj(mpv);
    pa = &mpv->dctpa;
    DCT_FsriInitPa(pa);
    pa->work = mpv->work;
    pa->blk = mpv->blk[0];
    pa->tbl = mpv->tbl36c;
    mpvlib_InitPicAtr(&mpv->picatr);
    mpv->errflg = 0;
    mpv->nerr = 0;
    mpv->dctbl_y = mpvvlc_y_dcsiz;
    mpv->dctbl_c = mpvvlc_c_dcsiz;
    mpv->m2v_mode = 0;
    mpv->stc[0] = 0;
    mpv->stc[1] = 0;
    mpv->stc[2] = 0;
    mpv->dcprec = 0;
    mpv->intra_func = MPVABDEC_IntraBlock;
    mpv->nintra_func = MPVABDEC_NintraBlock;
    mpv->mbcb_cnt = mpv->cond[MPV_COND_MBCB_INTERVAL];
    for (i = 0; i < 4; i++) {
        MPV_SetUsrSj(mpv, i, NULL, NULL, NULL);
    }
    MPV_SetPicUsrBuf(mpv, NULL, 0);
    mpv->stat = MPVLIB_STAT_READY;
    return mpv;
}

/* The two block counters of the handle's IDCT parameter block. */
void MPV_GetDctCnt(MPV hn, Sint32 *cnt0, Sint32 *cnt1) {
    MPV_OBJ *mpv = hn;
    DCT_PA *dctpa = &mpv->dctpa;

    *cnt0 = dctpa->cnt0;
    *cnt1 = dctpa->cnt1;
}

Sint32 MPV_Destroy(MPV hn) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF030201);
    }
    MPVM2V_Destroy(mpv);
    mpvlib_FreeLc(mpv, MPVLIB_HN_SIZE);
    mpv->stat = MPVLIB_STAT_STOP;
    return 0;
}

/* Puts the memory into the locked cache, set to zero, when that is on. (PS2 0x199198) */
static void mpvlib_AllocLc(void *adr, Sint32 size) {
    register Uint8 *p = adr;
    register Sint32 i;

    if (mpvlib_libwork.hid2 & MPVLIB_HID2_LCE) {
        for (i = 0; i < size; i += 0x20) {
            // clang-format off
            asm {
                dcbi p, i
                dcbz_l p, i
            }
            // clang-format on
        }
    }
}

/* Takes the memory out of the locked cache again. (PS2 0x1991A0) */
static void mpvlib_FreeLc(void *adr, Sint32 size) {
    register Uint8 *p = adr;
    register Sint32 i;

    if (mpvlib_libwork.hid2 & MPVLIB_HID2_LCE) {
        for (i = 0; i < size; i += 0x20) {
            asm { dcbi p, i }
        }
    }
}

/* Default (empty) macroblock callback. */
void MPV_MbCbFn(void) {}

/* Sets a condition of the handle, or, when hn is NULL, that of all handles and the default of new
 * ones. */
Sint32 MPV_SetCond(MPV hn, Sint32 id, Sint32 val) {
    MPV_OBJ *mpv = hn;
    Sint32 *cond;

    if (id == 8 && val == 0) {
        val = (Sint32)MPV_MbCbFn;
    }
    if (mpv == NULL) {
        mpvlib_SetCondAll(id, val);
        cond = mpvlib_libwork.cond;
    } else {
        if (MPVLIB_CheckHn(mpv) != 0) {
            return MPVERR_SetCode(NULL, 0xFF030202);
        }
        cond = mpv->cond;
    }
    cond[id] = val;
    MPVM2V_SetCond(mpv, id, val);
    return 0;
}

/* (PS2 0x199278) */
static void mpvlib_SetCondAll(Sint32 id, Sint32 val) {
    Sint32 nhn = mpvlib_libwork.nhn;
    MPV_OBJ *hn = mpvlib_libwork.hn;
    Sint32 i;

    for (i = 0; i < nhn; i++) {
        if (hn->stat == MPVLIB_STAT_READY) {
            hn->cond[id] = val;
        }
        hn = MPVLIB_NEXT_HN(hn);
    }
}

/* Decoder condition `id` of the handle, or the library default when hn is NULL. */
Sint32 MPV_GetCond(MPV hn, Sint32 id, Sint32 *val) {
    MPV_OBJ *mpv = hn;
    Sint32 *cond;

    if (mpv == NULL) {
        cond = mpvlib_libwork.cond;
    } else {
        if (MPVLIB_CheckHn(mpv) != 0) {
            return MPVERR_SetCode(NULL, 0xFF030210);
        }
        cond = mpv->cond;
    }
    *val = cond[id];
    return 0;
}

/* -1 for a NULL or not ready handle; the handle is recorded in mpvlib_mpvobj. */
Sint32 MPVLIB_CheckHn(MPV_OBJ *mpv) {
    mpvlib_mpvobj = mpv;
    if (mpv == NULL) {
        return -1;
    }
    if (mpv->stat != MPVLIB_STAT_READY) {
        return -1;
    }
    return 0;
}
