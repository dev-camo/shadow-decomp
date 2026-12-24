#ifndef CRI_SFX_H
#define CRI_SFX_H

/* CRI SFX (sfx_*.c), the converter for frames: the description of a frame, the handle and the
 * library's work. */
#include "CRI/cri_xpt.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Planes that the frame records have room for. The formats of this version use three at most. */
#define SFX_PLN_MAX 4

/* Formats of the frame to convert. The names are inferred; they and the values are those of the
 * player's MWSFD_BUFFMT_*. */
#define SFX_FRMFMT_MB_YCC420 1
#define SFX_FRMFMT_MB_ARGB8888 2
#define SFX_FRMFMT_PLN_YCC420 3

/* one colour plane of a frame */
typedef struct {
    Uint8 *buf;    /* 0x00 */
    Sint32 width;  /* 0x04 */
    Sint32 height; /* 0x08 */
    Sint32 pitch;  /* 0x0C line stride */
} SFX_PLN;
CHECK_SIZEOF(SFX_PLN, 0x10);

/* The frame description handed to the registered converters: the frame format followed by the Y,
 * Cb and Cr planes. As a destination only the first plane is filled. The size is that of the
 * zeroed frame records on the stack of the converter (sfx_cnv.c). */
typedef struct {
    Sint32 frmfmt;            /* 0x00 1: one plane, 3: three planes */
    SFX_PLN pln[SFX_PLN_MAX]; /* 0x04 */
} SFX_FRM;
CHECK_SIZEOF(SFX_FRM, 0x44);

/* One plane of the frame to convert. */
typedef struct {
    Uint8 *buf;        /* 0x00 */
    Sint32 pitch;      /* 0x04 line stride */
    Sint32 height;     /* 0x08 */
    Sint32 field_0x0C; /* 0x0C */
} SFX_SRCPLN;
CHECK_SIZEOF(SFX_SRCPLN, 0x10);

/* How the picture of a frame is coded. The record's name follows mwsfsfx_SetFrmDetail, which fills
 * it. */
typedef struct {
    Sint32 picture_structure;  /* 0x00 1: top field, 2: bottom field, 3: frame */
    Sint32 chroma_format;      /* 0x04 1: 4:2:0, 2: 4:2:2, 3: 4:4:4 */
    Sint32 progressive_frame;  /* 0x08 */
    Sint32 top_field_first;    /* 0x0C */
    Sint32 repeat_first_field; /* 0x10 */
    Sint32 chromapos_h;        /* 0x14 horizontal chroma position: 0 or 1 */
    Sint32 chromapos_v;        /* 0x18 vertical chroma position: 0 or 1 */
} SFX_FRMDETAIL;
CHECK_SIZEOF(SFX_FRMDETAIL, 0x1C);

/* The frame to convert. The player fills this record from its own one for every conversion
 * (mwsfsfx_CnvFrmInfToSfx). Its size follows from the Xbox release, whose
 * MWSFSFX_CnvFrmClipByCbFunc (0x3418F0) reserves 0xDC bytes for it and an SFX_FRM. */
typedef struct {
    Sint32 frmfmt;               /* 0x00 SFX_FRMFMT_* */
    SFX_SRCPLN pln[SFX_PLN_MAX]; /* 0x04 */
    Sint32 width;                /* 0x44 */
    Sint32 height;               /* 0x48 */
    Sint32 frmno;                /* 0x4C argument of the table builders */
    Sint8 *tag_ptr;              /* 0x50 the converter's tag information (SFX_GetTagInf) */
    Sint32 tag_len;              /* 0x54 its length */
    Sint32 field_0x58;           /* 0x58 */
    Sint32 field_0x5C;           /* 0x5C */
    SFX_FRMDETAIL frmdetail;     /* 0x60 */
    Sint32 field_0x7C[3];        /* 0x7C */
    Uint8 *usrdat;               /* 0x88 SUD record from the picture user data, NULL for none */
    Sint32 usrsiz;               /* 0x8C its size */
    Sint32 coladj;               /* 0x90 the colours have to be adjusted (MWSFD_IsColAdjFrame) */
    Sint32 fxtype;               /* 0x94 composition mode given with the frame (SFX_COMPO_*) */
} SFX_SRCFRM;
CHECK_SIZEOF(SFX_SRCFRM, 0x98);

/* Composition modes: values of SFX_OBJ.compo and of SFX_SRCFRM.fxtype, and results of
 * SFXINF_GetStmInf. The player's MWSFD_COMPO_* have the values and names of the first six; the
 * names of the others are inferred from the tables that they use. */
#define SFX_COMPO_AUTO 0        /* the one that SFXINF_GetStmInf gives */
#define SFX_COMPO_OPAQ 0x11     /* opaque */
#define SFX_COMPO_ALPHFULL 0x21 /* a full alpha channel, in the lower half of the picture */
#define SFX_COMPO_ALPHLUMI 0x31 /* alpha from the luminance */
#define SFX_COMPO_ALPH3 0x41    /* three alpha values, with the table that the frame gives */
#define SFX_COMPO_ALPH3110 0x51 /* with SFX_TBL_ALP3110 */
#define SFX_COMPO_ALPH3211 0x61 /* with SFX_TBL_ALP3211 */
#define SFX_COMPO_0x71 0x71
#define SFX_COMPO_0xF1 0xF1
#define SFX_COMPO_Z 0x101 /* a picture with depths */
#define SFX_COMPO_0x111 0x111
#define SFX_COMPO_COLADJ 0x1001 /* opaque, with adjusted colours (SFX_TBL_COLADJ) */

/* Third argument of the registered converters. tbl is always set; work, height and split are set
 * only by sfxcnv_ExecCnvFrmByCbFunc. */
typedef struct {
    Uint8 *tbl;           /* 0x00 conversion table, NULL for none */
    void *work;           /* 0x04 the work area of the handle */
    Sint32 field_0x08[4]; /* 0x08 */
    Sint32 height;        /* 0x18 output height */
    Sint32 split;         /* 0x1C 1 when the picture is split in fields */
} SFX_CNVARG;
CHECK_SIZEOF(SFX_CNVARG, 0x20);

/* A converter registered with SFX_SetCnvFrmCbFunc or SFX_SetCopyAlphaCbFunc: converts the source
 * frame into the destination. */
typedef void (*SFX_CNVFN)(const SFX_FRM *src, const SFX_FRM *dst, const SFX_CNVARG *arg);

/* The table maker registered with SFX_SetMakeColAdjTableCbFunc: builds the colour adjustment table
 * at tbl. */
typedef void (*SFX_TBLFN)(void *tbl);

/* The Z conversion object (sfx_zmv.c) and the alpha object (sfx_alp.c). */
typedef struct SFXZ_OBJ SFXZ_OBJ;
typedef struct SFXA_OBJ SFXA_OBJ;

/* Table makers registered in the alpha object (cftyp422_ppc.c). */
typedef void (*SFXA_MakeAlp3Fn)(void *tbl, Uint8 alp0, Uint8 alp1, Uint8 alp2);
typedef void (*SFXA_MakeLumiFn)(Sint32 mode, Sint32 lo, Sint32 hi, void *tbl);

/* The first three arguments to CFT_MakeArgb8888AlpLumiTbl. Names and grouping inferred. */
typedef struct SFXA_LUMI {
    Sint32 mode; /* 0x00 alpha falls over the ramp for mode 1 and rises otherwise */
    Sint32 lo;   /* 0x04 first luma value of the ramp */
    Sint32 hi;   /* 0x08 last luma value of the ramp */
} SFXA_LUMI;
CHECK_SIZEOF(SFXA_LUMI, 0xC);

/* The alpha object (sfx_alp.c). Both fixed-level makers receive the same three
 * consecutive bytes in order. Their grouping as an array is inferred. */
struct SFXA_OBJ {
    Sint32 used;                  /* 0x00 */
    Sint32 need_update;           /* 0x04 luma table update pending */
    SFXA_LUMI lumi;               /* 0x08 */
    Uint8 alp[3];                 /* 0x14 fixed alpha levels */
    SFXA_MakeLumiFn make_lumi;    /* 0x18 */
    SFXA_MakeAlp3Fn make_alp3110; /* 0x1C */
    SFXA_MakeAlp3Fn make_alp3211; /* 0x20 */
};
CHECK_OFFSETOF(SFXA_OBJ, lumi, 0x08);
CHECK_OFFSETOF(SFXA_OBJ, alp, 0x14);
CHECK_OFFSETOF(SFXA_OBJ, make_lumi, 0x18);
CHECK_SIZEOF(struct SFXA_OBJ, 0x24);

/* A tag of the stream information as the converter and its Z object keep it (name and members
 * inferred). */
typedef struct {
    Sint32 set;        /* 0x00 1 once the members below are set */
    Sint8 *ptr;        /* 0x04 contents of the tag, NULL when the stream does not have it */
    Sint32 len;        /* 0x08 */
    Sint32 field_0x0C; /* 0x0C */
} SFX_TAGINF;
CHECK_SIZEOF(SFX_TAGINF, 0x10);

/* Values of SFX_OBJ.tblptn: the conversion table currently built in buf[0] (names inferred). */
#define SFX_TBL_LUMI 1      /* luma range expansion */
#define SFX_TBL_ALP_LUMI 2  /* alpha from the luma (sfx_alp.c) */
#define SFX_TBL_ALP3110 4   /* three alpha levels, "3110" (sfx_alp.c) */
#define SFX_TBL_ALP3211 5   /* three alpha levels, "3211" (sfx_alp.c) */
#define SFX_TBL_Z16 0x0B    /* 16-bit Z (sfx_zmv.c) */
#define SFX_TBL_Z24 0x0C    /* 24-bit Z: no table is made for it */
#define SFX_TBL_Z32 0x0D    /* 32-bit Z (sfx_zmv.c) */
#define SFX_TBL_COLADJ 0x15 /* colour adjustment, by the function that the caller has set */
#define SFX_TBL_NONE 0x64   /* no table is used */

/* A buffer in the work area of the frame conversion (name inferred). */
typedef struct {
    Uint8 *ptr;  /* 0x00 */
    Sint32 size; /* 0x04 */
} SFX_WORKBUF;
CHECK_SIZEOF(SFX_WORKBUF, 0x8);

/* A converter handle (sfx_lib.c, sfx_set.c, sfx_cnv.c). Fields are named where SFX_Create,
 * SFX_Destroy or the converter establishes their role; the rest keep offset names. */
typedef struct SFX_OBJ {
    Sint32 used;           /* 0x00 handle is taken */
    Sint32 compo;          /* 0x04 composition mode (SFX_COMPO_*) */
    Sint32 outbuf_width;   /* 0x08 output buffer size, 0 for the frame size */
    Sint32 outbuf_height;  /* 0x0C */
    Sint32 unit_width;     /* 0x10 unit of outbuf_width: 0 when it is given in bytes */
    SFX_TAGINF taginf;     /* 0x14 the stream information */
    SFXZ_OBJ *sfxz;        /* 0x24 */
    Sint32 zscale;         /* 0x28 see SFX_SetOutZscale */
    Sint32 zoffset;        /* 0x2C see SFX_SetOutZoffset */
    SFXA_OBJ *sfxa;        /* 0x30 */
    Sint32 tblptn;         /* 0x34 SFX_TBL_*: the table in buf[0] */
    Uint8 *buf[4];         /* 0x38 four consecutive 0x400-byte buffers carved from the work */
    Sint32 field_0x48[2];  /* 0x48 */
    void *work;            /* 0x50 the work area handed to SFX_Create */
    Sint32 wsize;          /* 0x54 its size */
    Sint32 split_field;    /* 0x58 split in fields: 0 never, 1 always, -1 by the user data */
    Sint32 prog_out;       /* 0x5C */
    Sint32 field_0x60;     /* 0x60 */
    Sint32 bottom_up;      /* 0x64 the output planes run bottom-up */
    SFX_CNVFN cnvfn;       /* 0x68 converter of the frame */
    SFX_CNVFN alpfn;       /* 0x6C converter of the alpha part */
    SFX_TBLFN tblfn;       /* 0x70 builds the colour adjustment table in buf[0] */
    Sint32 pixel_size;     /* 0x74 bytes of an output pixel; the name is inferred */
    void *cnvwork;         /* 0x78 see SFX_SetCnvFrmWork */
    Sint32 cnvwsize;       /* 0x7C */
    SFX_WORKBUF cnvbuf[3]; /* 0x80 */
} SFX_OBJ;
CHECK_SIZEOF(SFX_OBJ, 0x98);

/* Error callback installed by SFX_SetErrFn. */
typedef void (*SFX_ERRFN)(void *obj, const Char8 *msg);

#define SFX_MAX_HN 8
#define SFX_BUF_SIZE 0x400

/* Smallest work area SFX_Create accepts: 0x3000 plus the slack for rounding its start up to 32
 * bytes. */
#define SFX_MIN_WORK_SIZE (0x3000 + 0x1F)

/* The library work: the handle table and the error callback. */
typedef struct {
    Sint32 hn_cnt;          /* 0x00 handles in use */
    Sint32 max_hn;          /* 0x04 */
    SFX_ERRFN errfn;        /* 0x08 */
    void *errobj;           /* 0x0C */
    Sint32 err_cnt;         /* 0x10 errors reported so far */
    Sint32 ccir_fx;         /* 0x14 see SFX_GetCcirFx */
    SFX_OBJ hn[SFX_MAX_HN]; /* 0x18 */
    Sint32 field_0x4D8[4];  /* 0x4D8 */
} SFX_LIBWORK;
CHECK_SIZEOF(SFX_LIBWORK, 0x4E8);

/* sfx_lib.c */
void SFX_Init(void);
const Char8 *sfx_GetVersionStr(void);
void SFX_Finish(void);
void SFX_SetErrFn(SFX_ERRFN fn, void *obj);
SFX_OBJ *SFX_Create(void *work, Sint32 wsize);
void SFX_Destroy(SFX_OBJ *sfx);
void SFXLIB_Error(SFX_OBJ *sfx, SFX_SRCFRM *frm, const Char8 *msg);
void SFX_SetCcirFx(Sint32 ccir_fx);
Sint32 SFX_GetCcirFx(void);
Sint32 SFX_GetForceSplitField(void);

/* sfx_set.c */
void SFX_SetCompoMode(SFX_OBJ *sfx, Sint32 compo);
Sint32 SFX_GetCompoMode(SFX_OBJ *sfx);
void SFX_SetOutBufSize(SFX_OBJ *sfx, Sint32 width, Sint32 height);
void SFX_GetOutBufSize(SFX_OBJ *sfx, Sint32 *width, Sint32 *height);
/* Unit of the width given to SFX_SetOutBufSize: 0 for bytes. */
void SFX_SetUnitWidth(SFX_OBJ *sfx, Sint32 unit_width);
void SFX_SetTagInf(SFX_OBJ *sfx, Sint8 *tag_ptr, Sint32 tag_len);
void SFX_GetTagInf(SFX_OBJ *sfx, Sint8 **tag_ptr, Sint32 *tag_len);
/* Scale and offset of the output Z values, 1 and 0 at first. Nothing in this version reads them. */
void SFX_SetOutZscale(SFX_OBJ *sfx, Sint32 zscale);
Sint32 SFX_GetOutZscale(SFX_OBJ *sfx);
void SFX_SetOutZoffset(SFX_OBJ *sfx, Sint32 zoffset);
Sint32 SFX_GetOutZoffset(SFX_OBJ *sfx);
Sint32 SFX_GetSplitField(SFX_OBJ *sfx);
Sint32 SFX_GetProgOut(SFX_OBJ *sfx);
void SFX_SetCnvBottomUp(SFX_OBJ *sfx, Sint32 bottom_up);
Sint32 SFX_GetCnvBottomUp(SFX_OBJ *sfx);
void SFX_ShiftYccPtrByPix(SFX_SRCFRM *frm, Sint32 x, Sint32 y);

/* sfx_cnv.c */
void SFX_MakeTable(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 tbl);
void SFXCNV_MakeCcirFromY(Uint8 *tbl);
void SFX_MakeTblZ16(SFX_OBJ *sfx, SFX_SRCFRM *frm);
void SFX_MakeTblZ32(SFX_OBJ *sfx, SFX_SRCFRM *frm);
void SFX_SetCnvFrmCbFunc(SFX_OBJ *sfx, SFX_CNVFN fn);
void SFX_SetCopyAlphaCbFunc(SFX_OBJ *sfx, SFX_CNVFN fn);
void SFX_SetMakeLumiTableCbFunc(SFX_OBJ *sfx, SFXA_MakeLumiFn fn);
void SFX_SetMakeAlp3TableCbFunc(SFX_OBJ *sfx, SFXA_MakeAlp3Fn fn);
void SFX_SetMakeAlp3110TableCbFunc(SFX_OBJ *sfx, SFXA_MakeAlp3Fn fn);
void SFX_SetMakeColAdjTableCbFunc(SFX_OBJ *sfx, SFX_TBLFN fn);
void SFX_CnvFrmByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst);
void sfxcnv_MakeCftSrcBuf(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *out);
void sfxcnv_ExecCopyAlphaByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst);
void SFX_SetBytePerPixelOutBuf(SFX_OBJ *sfx, Sint32 pixel_size);
void SFX_MakeCftDstBuf(SFX_OBJ *sfx, SFX_SRCFRM *frm, Uint8 *buf, SFX_FRM *dst, Sint32 x, Sint32 y,
                       Sint32 width, Sint32 height);
void SFX_SetCnvFrmWork(SFX_OBJ *sfx, Sint32 width, Sint32 height, Sint32 compo, void *work,
                       Sint32 wsize);
Sint32 SFX_CalcCnvFrmWorkSize(Sint32 width, Sint32 height, Sint32 compo, Sint32 *size0,
                              Sint32 *size1, Sint32 *size2);

/* sfx_inf.c */
Sint32 SFXINF_GetStmInf(SFX_SRCFRM *frm, const Char8 *tag);

/* sfx_sud.c */
void SFXSUD_Init(void);
void SFXSUD_Finish(void);

/* frmno of the table builders below: the same argument for all four, which the caller passes from
 * SFX_SRCFRM.frmno. SFXZ_MakeCnvZTbl uses it as the frame index into the "ZMFDATA" tag; the SFXA
 * builders do not use it. */

/* sfx_alp.c */
void SFXA_Init(void);
void SFXA_Finish(void);
SFXA_OBJ *SFXA_Create(void);
void SFXA_Destroy(SFXA_OBJ *sfxa);
void SFXA_MakeAlpLumiTbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl);
void SFXA_MakeAlp3110Tbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl);
void SFXA_MakeAlp3211Tbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl);
Sint32 SFXA_IsNeedUpdateLumiTbl(SFXA_OBJ *sfxa);

/* sfx_zmv.c */
void SFXZ_Init(void);
void SFXZ_Finish(void);
SFXZ_OBJ *SFXZ_Create(void);
void SFXZ_Destroy(SFXZ_OBJ *sfxz);
void SFXZ_SetTagInf(SFXZ_OBJ *sfxz, Sint8 *tag_ptr, Sint32 tag_len);
void SFXZ_GetZfrmRange(SFXZ_OBJ *sfxz, Sint32 frmno, Uint32 *zorg_min, Uint32 *zorg_max);
void SFXZ_MakeCnvZTbl(SFXZ_OBJ *sfxz, Sint32 frmno, void *tbl);
void SFXZ_SetZclip(SFXZ_OBJ *sfxz, Float32 znear, Float32 zfar);
Bool SFXZ_IsSetZclip(SFXZ_OBJ *sfxz);
void SFXZ_SetZbufType(Sint32 type);
Sint32 SFXZ_GetZbufType(void);
void SFX_CnvFrmZ16(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf);
void SFX_CnvFrmZ24(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf);
void SFX_CnvFrmZ32(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf);
void SFX_SetZbit(SFX_OBJ *sfx, Sint32 zbit);

#ifdef __cplusplus
}
#endif

#endif
