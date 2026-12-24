#ifndef CRI_MWSFD_H
#define CRI_MWSFD_H

/* CRI Sofdec MW player (mwsfd*.c, mwstm.c, mwsfx_ARGB8888PLN.c), what its files share. The part for
 * a game is in CRI/crimwsfd.h; the mwPly functions here are not in CRI's header. The members are in
 * the order and have the size of this version; those without a proper name are unknown. */
#include "CRI/adx_stm.h"
#include "CRI/cri_xpt.h"
#include "CRI/crimwsfd.h"
#include "CRI/lsc.h"
#include "CRI/sfd.h"
#include "CRI/sfx.h"
#include "CRI/sj.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MWPLY_OBJ MWPLY_OBJ;

typedef struct MWSST_OBJ MWSST_OBJ;
typedef MWSST_OBJ *MWSST;

/* A side stream, i.e. a second sound stream (mwsfdsst.c). The player has one; its hn points at a
 * second one, which stands for the handle of the library that decodes the stream. */
struct MWSST_OBJ {
    /* 0x00 */ Sint32 used;
    /* 0x04 */ void *work; /* arguments of MWSST_Create, which this game does not have */
    /* 0x08 */ Sint32 wksize;
    /* 0x0C */ SJ sj;
    /* 0x10 */ Sint32 stmno; /* element stream number: the stream id is 0xC0 + stmno */
    /* 0x14 */ MWSST hn;
};
CHECK_SIZEOF(MWSST_OBJ, 0x18);

/* The functions of that library (mwsstmng.ifc). The names of the members are inferred from the
 * functions that call them. For Init, CalcWorkSize, Create and GetTime those are only in the
 * PlayStation 2 release (0x1A28D8, 0x1A29A0, 0x1A2A08 and 0x1A2BC0). */
typedef struct {
    /* 0x00 */ void (*Init)(void);
    /* 0x04 */ void (*Finish)(void);
    /* 0x08 */ Sint32 (*CalcWorkSize)(Sint32 *hnsize, Sint32 *bsize, Sint32 *xsize);
    /* 0x0C */ MWSST (*Create)(void *work, Sint32 hnsize);
    /* 0x10 */ void (*Destroy)(MWSST hn);
    /* 0x14 */ void (*StartSj)(MWSST hn, SJ sj);
    /* 0x18 */ void (*Stop)(MWSST hn);
    /* 0x1C */ Sint32 (*GetStat)(MWSST hn);
    /* 0x20 */ void (*GetTime)(MWSST hn, Sint32 *ncount, Sint32 *tscale);
    /* 0x24 */ void (*Pause)(MWSST hn, Sint32 sw);
    /* 0x28 */ void (*SetOutVol)(MWSST hn, Sint32 vol);
    /* 0x2C */ Sint32 (*GetOutVol)(MWSST hn);
} MWSST_IF;
CHECK_SIZEOF(MWSST_IF, 0x30);

typedef struct {
    /* 0x00 */ MWSST_IF *ifc;
    /* 0x04 */ Sint32 cnt; /* number of created handles */
} MWSST_MNG;
CHECK_SIZEOF(MWSST_MNG, 0x8);

/* What the Sofdec header callback (mwsffrm_AnalySofdecHeader) recorded about the video of one
 * header. */
typedef struct {
    /* 0x00 */ Sint32 valid;
    /* 0x04 */ Sint32 no;     /* header count when the header was seen */
    /* 0x08 */ Sint32 coladj; /* the colours have to be adjusted (colour type 3) */
    /* 0x0C */ Sint32 maxfrm; /* frame count, -1 when unknown */
    /* 0x10 */ Sint32 fxtype; /* SFX_COMPO_* of the video */
} MWSFFRM_SFHINF;
CHECK_SIZEOF(MWSFFRM_SFHINF, 0x14);

#define MWSFFRM_SFHINF_NUM 8

/* smallest buffer for the additional information (mwPlyAttachAddInfBuf) */
#define MWSFD_ADDINF_BSIZE 0x20000

/* blocks of component work a player takes */
#define MWSFD_CWK_NUM 32

/* Picture user data buffer description (MWPLY_OBJ.picusr and what picusr_ptr points at). */
typedef struct {
    /* 0x00 */ void *buf;
    /* 0x04 */ Sint32 bsize;
    /* 0x08 */ Sint32 usize; /* bytes per picture */
} MWSFD_PICUSR;
CHECK_SIZEOF(MWSFD_PICUSR, 0xC);

/* The user's work for the component buffers; buf is NULL when they come from the callbacks. The
 * names of the record and its members are inferred. */
typedef struct {
    /* 0x00 */ Sint8 *buf;
    /* 0x04 */ Uint32 size;
    /* 0x08 */ Sint8 *ptr; /* next free byte */
    /* 0x0C */ Uint32 used;
} MWSFD_CWK;
CHECK_SIZEOF(MWSFD_CWK, 0x10);

/* The user's buffer for a copy of the tag block (mwPlyAttachAddInfBuf); the name of the record is
 * inferred. */
typedef struct {
    /* 0x00 */ Sint8 *buf;
    /* 0x04 */ Sint32 bsize;
} MWSFD_ADDINF;
CHECK_SIZEOF(MWSFD_ADDINF, 0x8);

/* The tag block found in the additional-info stream; the name of the record is inferred. */
typedef struct {
    /* 0x00 */ Sint32 set; /* the stream has been searched */
    /* 0x04 */ Sint8 *ptr; /* NULL when it has no tag block */
    /* 0x08 */ Sint32 len;
} MWSFD_TAGINF;
CHECK_SIZEOF(MWSFD_TAGINF, 0xC);

/* How the picture of a frame is coded, as SFD_FRMM2V (sfd.h) has it. The record's name follows
 * mwsffrm_SaveFrmDetail, which fills it. */
typedef struct {
    Sint32 picture_structure;  /* 0x00 */
    Sint32 chroma_format;      /* 0x04 */
    Sint32 progressive_frame;  /* 0x08 */
    Sint32 top_field_first;    /* 0x0C */
    Sint32 repeat_first_field; /* 0x10 */
    Sint32 chromapos_h;        /* 0x14 */
    Sint32 chromapos_v;        /* 0x18 */
    Sint32 x1c;                /* 0x1C always 0, not used */
} MWSFD_FRMDETAIL;
CHECK_SIZEOF(MWSFD_FRMDETAIL, 0x20);

/* MW player object (0x2A8 bytes; the libwork holds eight). Only the fields the sourced code uses
 * are named. */
struct MWPLY_OBJ {
    /* 0x000 */ Sint32 used; /* 1 for a created handle */
    /* 0x004 */ MwsfdStat stat;
    /* 0x008 */ MwsfdCrePrm prm;
    /* 0x038 */ Sint32 x38;
    /* 0x03C */ SFD sfd;
    /* 0x040 */ ADXSTM stm;
    /* 0x044 */ void *adxt; /* ADXT handle of the SFD handle (SFD_GetTrHn), NULL when it has none */
    /* 0x048 */ LSC lsc;
    /* 0x04C */ Sint32 compo_fix; /* composition mode given at creation */
    /* 0x050 */ Sint32 compo;     /* composition mode of the converter */
    /* 0x054 */ MwsfdFrmSync frmsync;
    /* 0x058 */ Sint32 sjbsiz;    /* size of the file stream joint's ring buffer, set at creation */
    /* 0x05C */ Sint32 sleep_bdr; /* sleeping at the SVM idle border */
    /* 0x060 */ Sint32 mwply_svr_flg; /* the handle's server step is running */
    /* 0x064 */ Sint32 sfd_svr_flg;   /* SFD_ExecOne is running for the handle */
    /* 0x068 */ Sint32 dec_svr_flg;   /* the player state machine is running */
    /* 0x06C */ Sint32 x6c;           /* set to 1 at creation */
    /* 0x070 */ Sint8 linkstm;        /* concatenated play is on */
    /* 0x071 */ Sint8 linkstm_req;    /* end of the linked streams requested */
    /* 0x072 */ Sint8 pause_flg;
    /* 0x073 */ Uint8 x73;
    /* 0x074 */ Sint32 x74;
    /* 0x078 */ SFD_VFRM_INF *curfrm;      /* the frame that was taken last */
    /* 0x07C */ Sint32 ngetfrm;            /* frames taken */
    /* 0x080 */ Sint32 nrelfrm;            /* frames given back */
    /* 0x084 */ Sint32 nskipdisp;          /* frames skipped by mwPlyGetCurFrm */
    /* 0x088 */ MWSFD_FRMDETAIL frmdetail; /* of the frame that was taken last */
    /* 0x0A8 */ SFX_OBJ *sfx;              /* the frame converter handle */
    /* 0x0AC */ void *sfx_wk;              /* work of the frame converter handle */
    /* 0x0B0 */ Sint32 sfx_wksiz;
    /* 0x0B4 */ Sint32 sfh_cnt; /* Sofdec headers seen */
    /* 0x0B8 */ Sint32 sfh_cur; /* header number of the current frame */
    /* 0x0BC */ Sint32 sfh_wr;  /* next sfhinf slot */
    /* 0x0C0 */ MWSFFRM_SFHINF sfhinf[MWSFFRM_SFHINF_NUM];
    /* 0x160 */ MWSFD_PICUSR picusr; /* the player's own buffer, used unless the caller gives one */
    /* 0x16C */ MWSFD_PICUSR user_picusr; /* the caller's buffer (name inferred) */
    /* 0x178 */ MWSFD_PICUSR *picusr_ptr; /* the one of the two in use */
    /* 0x17C */ SJ ainf_sj;               /* additional-info stream joint */
    /* 0x180 */ Sint8 *ainf_buf;
    /* 0x184 */ Sint32 ainf_bsize;
    /* 0x188 */ MWSFD_ADDINF addinf; /* the user's buffer */
    /* 0x190 */ Sint32 tag_no;       /* header number of the last tag update, -1 for none */
    /* 0x194 */ MWSFD_TAGINF taginf;
    /* 0x1A0 */ Sint32 x1a0;
    /* 0x1A4 */ Char8 *fname;
    /* 0x1A8 */ Sint32 fname_siz;     /* capacity of the file name buffer */
    /* 0x1AC */ Sint32 stm_start_req; /* start the file stream on the next server step */
    /* 0x1B0 */ void *dir;
    /* 0x1B4 */ Sint32 ofst;
    /* 0x1B8 */ Sint32 nsct;
    /* 0x1BC */ SJ sji;
    /* 0x1C0 */ SJ file_sj;        /* stream joint of the file stream controller */
    /* 0x1C4 */ Uint32 sisj_adr;   /* the ring buffer of file_sj: address */
    /* 0x1C8 */ Sint32 sisj_size;  /* size without the extra bytes */
    /* 0x1CC */ Sint32 sisj_xsize; /* number of extra bytes */
    /* 0x1D0 */ Sint32 sup_kind;   /* supply of the stream joint given by the caller (SFBUF_SUP) */
    /* 0x1D4 */ Sint32 sup_ofst;
    /* 0x1D8 */ Sint32 sup_size;
    /* 0x1DC */ Sint32 sup_xsize;
    /* 0x1E0 */ SJ mem_sj; /* memory stream joint */
    /* 0x1E4 */ void *mem_buf;
    /* 0x1E8 */ Sint32 mem_size;
    /* 0x1EC */ MWSFD_CWK cwk;
    /* 0x1FC */ Sint32 cwk_cnt; /* blocks allocated */
    /* 0x200 */ void *cwk_tbl[MWSFD_CWK_NUM];
    /* 0x280 */ MWSST_OBJ sst;
    /* 0x298 */ Uint8 x298[8];
    /* 0x2A0 */ Sint32 x2a0;   /* cleared when the decoder is stopped */
    /* 0x2A4 */ Sint32 frmapi; /* functions the frames are taken with (mwsffrm_CheckFrmApi) */
};
CHECK_SIZEOF(MWPLY_OBJ, 0x2A8);

#define MWSFD_MAX_HN 8

/* Library work (mwsfdlib.c, 0x15AC bytes): the player handles and the library-wide settings. */
typedef struct {
    /* 0x00 */ Sint32 x00;
    /* 0x04 */ MwsfdInitPrm iprm; /* disp_latency less the two that the library needs itself */
    /* 0x24 */ Sint32 svr_bdr;    /* a handle is sleeping at the idle border */
    /* 0x28 */ void *(*malloc_fn)(void *obj, Uint32 size); /* component work allocator */
    /* 0x2C */ void (*free_fn)(void *obj, void *ptr);
    /* 0x30 */ void *mem_obj; /* the object both are called with */
    /* 0x34 */ Sint32 x34;
    /* 0x38 */ Sint32 use_picusr;             /* picture user data is captured */
    /* 0x3C */ Sint32 pause_bdr;              /* pausing waits for the decode server border */
    /* 0x40 */ Sint32 (*pre_func)(void *obj); /* run before the decode server step */
    /* 0x44 */ void *pre_obj;
    /* 0x48 */ Sint32 (*post_func)(void *obj); /* run after it */
    /* 0x4C */ void *post_obj;
    /* 0x50 */ Sint32 (*idle_func)(void *obj); /* run when no handle has work */
    /* 0x54 */ void *idle_obj;
    /* 0x58 */ Sint32 svr_flg;   /* decode server running */
    /* 0x5C */ Sint32 vsync_flg; /* the vsync server step is running; inferred */
    /* 0x60 */ Uint8 x60[0x68 - 0x60];
    /* 0x68 */ Sint32 errcode; /* last library error */
    /* 0x6C */ MWPLY_OBJ hn[MWSFD_MAX_HN];
} MWSFD_LIBWORK;
CHECK_SIZEOF(MWSFD_LIBWORK, 0x15AC);

extern MWSFD_LIBWORK mwsfd_libwork;
extern Sint32 mwsfd_init_flag;
extern Sint32 mwg_vcnt;

/* mwsfdsst.c */
extern MWSST_MNG mwsstmng;
void MWSST_Destroy(MWSST sst);
void MWSST_Reset(MWPLY_OBJ *mwply);
Sint32 MWSST_GetOutVol(MWSST sst);
void MWSST_SetOutVol(MWSST sst, Sint32 vol);
void MWSST_Pause(MWSST sst, Sint32 sw);
Sint32 MWSST_GetStat(MWSST sst);
void MWSST_Stop(MWSST sst);
void MWSST_StartSj(MWSST sst);

/* mwsfdlib.c */
MWSFD_LIBWORK *MWSFLIB_GetLibWorkPtr(void);
Sint32 MWSFD_GetUsePicUsr(void);
Sint32 MWSFD_GetPauseBdr(void);
Sint32 MWSFLIB_SetErrCode(Sint32 code);
void MWSFLIB_SfdErrFunc(void *obj, Sint32 code);
MWPLY MWSFD_GetErrMwplyHn(void);

/* mwsfdfrm.c */
MwsfdFrmSync MWSFD_GetFrmSync(MWPLY_OBJ *mwply);
void mwl_convFrmInfFromSFD(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm);
MwsfdBufFmt mwl_convBufFmtFromSFD(Sint32 sfdfmt);
MwsfdPtype mwl_convPtypeFromSFD(Sint32 sfdptype);
Sint32 mwl_convPtypeToSFD(MwsfdPtype ptype);
void mwl_convYccPlaneFromSFD(MPV_RFB *rfb, MwsfdYccPlane *ycc);
void MWSFFRM_AnalyTotalFrmNum(Sint8 *buf, Sint32 bsize, MwsfdHdrInf *hdrinf);
void MWSFFRM_InitSfhInfTable(MWPLY_OBJ *mwply);
void MWSFFRM_SetShfCbFn(MWPLY_OBJ *mwply);

/* mwsfdsfx.c */
void MWSFSFX_Init(void);
void MWSFSFX_Finish(void);
Sint32 MWSFSFX_CalcHnWorkSiz(Sint32 width, Sint32 height);
SFX_OBJ *MWSFSFX_Create(void *work, Sint32 wsize, Sint32 width, Sint32 height);
void MWSFSFX_Destroy(SFX_OBJ *sfx);
SFX_OBJ *MWSFSFX_GetSfxHn(MWPLY_OBJ *mwply);
void MWSFSFX_DecideCompoMode(MWPLY_OBJ *mwply, MwsfdFrmObj *frm);
Bool MWSFD_IsColAdjFrame(MWPLY_OBJ *mwply, MwsfdFrmObj *frm);
Bool MWSFD_IsColAdjFile(MWPLY_OBJ *mwply, Sint32 sfhno);
Sint32 MWSFD_GetFxType(MWPLY_OBJ *mwply, Sint32 sfhno);
void MWSFSFX_SetCompoMode(MWPLY_OBJ *mwply, Sint32 compo);
void mwPlyFxSetOutZscale(MWPLY mwply, Sint32 zscale);
Sint32 mwPlyFxGetOutZscale(MWPLY mwply);
void mwPlyFxSetOutZoffset(MWPLY mwply, Sint32 zoffset);
Sint32 mwPlyFxGetOutZoffset(MWPLY mwply);
Bool MWSFTAG_IsUseAinfSj(MwsfdCrePrm *prm);
SJ MWSFTAG_CreateAinfSj(MWPLY_OBJ *mwply);
void MWSFTAG_DestroyAinfSj(MWPLY_OBJ *mwply);
Sint32 MWSFTAG_SetAinfSj(MWPLY_OBJ *mwply);
void MWSFTAG_InitTagInf(MWPLY_OBJ *mwply);
void MWSFTAG_ResetAinfSj(MWPLY_OBJ *mwply);
void MWSFTAG_UpdateTagInf(MWPLY_OBJ *mwply);
void mwPlyAttachAddInfBuf(MWPLY mwply, void *buf, Sint32 bsize);
Sint32 MWSFTAG_ClearUsrSj(MWPLY_OBJ *mwply);
void MWSFD_MakeTblZ16(MWPLY_OBJ *mwply, MwsfdFrmObj *frm);
void MWSFD_MakeTblZ32(MWPLY_OBJ *mwply, MwsfdFrmObj *frm);
void MWSFSFX_CnvFrmByCbFunc(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *buf, SFX_CNVFN cnvfn);
void MWSFSFX_CnvFrmClipByCbFunc(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *buf, SFX_CNVFN cnvfn,
                                Sint32 x, Sint32 y, Sint32 width, Sint32 height);

/* mwsfdcre.c */
Sint32 mwPlyCalcWorkSfd(MwsfdCrePrm *cprm);
void MWSFCRE_SetSupplySj(MWPLY_OBJ *mwply);
void MWSFCRE_DestroySfd(SFD sfd);
void MWSFCRE_SetCondSfd(MWPLY_OBJ *mwply, MwsfdCrePrm *cprm, Sint32 disp_cycle,
                        Sint32 disp_latency);
Sint32 MWSFCRE_ResetSfdHn(MWPLY_OBJ *mwply);
void mwSfdDestroy(MWPLY mwply);
void MWSFD_Free(MWPLY_OBJ *mwply, void *ptr);

/* mwsfdset.c */
void MWSFD_SetCond(MWPLY_OBJ *mwply, Sint32 id, Sint32 val);
void MWSFD_SetFlowLimit(MWPLY_OBJ *mwply, Sint32 min, Sint32 max);
Bool MWSFD_IsEnableHndl(MWPLY mwply);

/* mwsfdply.c */
Sint32 mwPlySfdStandby(MWPLY mwply);
Sint32 mwPlySfdStart(MWPLY mwply);
void mwSfdStartFname(MWPLY mwply, const Char8 *fname);
void mwSfdStartFnameSub(MWPLY_OBJ *mwply, const Char8 *fname, Sint32 ofst, Sint32 nsct);
void mwSfdStopDec(MWPLY mwply);
void MWSFPLY_SetFlowLimit(MWPLY_OBJ *mwply);
void mwPlyChkSupply(MWPLY mwply);
void mwPlyStartMfs(MWPLY mwply, void *addr, Sint32 len);

/* mwsfdsvr.c */
void MWSFSVR_CheckForceSvrBdr(MWPLY_OBJ *mwply);
Sint32 MWSFSVR_VsyncThrdProc(void *obj);
Sint32 MWSFSVR_MainThrdProc(void *obj);
Sint32 MWSFSVR_IdleThrdProc(void *obj);
Sint32 MWSFSVR_GetDecSvrFromIprm(void);
Sint32 MWSFSVR_TimeServer(void *obj);
void mwSfdVsync(void);
Sint32 MWSFSVR_DecodeServer(void *obj);
Sint32 mwSfdExecSvrHndl(MWPLY mwply);
Sint32 mwsfd_ExecSvrHndl(MWPLY mwply);
void MWSFSVR_SetMwsfdSvrFlg(Sint32 flg);
void MWSFSVR_SetHnMwplySvrFlg(MWPLY_OBJ *mwply, Sint32 flg);
Sint32 MWSFSVR_GetHnMwplySvrFlg(MWPLY_OBJ *mwply);
void MWSFSVR_SetHnSfdSvrFlg(MWPLY_OBJ *mwply, Sint32 flg);
Bool MWSFSVR_IsSvrBdrHndl(MWPLY_OBJ *mwply);
void MWSFD_SetReqSvrBdrHn(MWPLY_OBJ *mwply, Sint32 sw);
Sint32 MWSFD_GetReqSvrBdrLib(void);
void mwlSfdSleepDecSvr(MWPLY_OBJ *mwply);

/* mwsfdsee.c */
void MWSFSEE_StartFnameSub1(MWPLY_OBJ *mwply, Sint32 ofst, Sint32 nsct);
void MWSFSEE_StartFnameSub2(MWPLY_OBJ *mwply, Sint32 ofst, Sint32 nsct);
void MWSFSEE_ChkSupply(MWPLY_OBJ *mwply);

/* mwsfdsl.c */
Bool MWSFLSC_IsFsStatErr(LSC lsc);
void MWSFLSC_SetFlowLimit(MWPLY_OBJ *mwply, Sint32 min);
void mwPlyLinkStm(MWPLY mwply, Sint32 sw);

/* mwsfdrna.c */
void MWSFRNA_SetOutVol(MWPLY_OBJ *mwply, Sint32 vol);
Sint32 MWSFRNA_GetOutVol(MWPLY_OBJ *mwply);

#ifdef __cplusplus
}
#endif

#endif
