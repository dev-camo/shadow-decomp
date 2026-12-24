/* CRI SFX (sfx_zmv.c): movies of Z values. The stream has 8 bits for a pixel. The table made here
 * turns them into values for a Z buffer with 16 or 32 bits, with the range that the stream names
 * (tags "ZMFSIZE" and "ZMFDATA") and the near and the far plane. Also the handles for that, and the
 * tags "ZMHDR" and "ZMVFRM".
 *
 * This game does not use the converters for Z frames at the end of the file and SFXZ_SetZclip; only
 * their messages and constants are left. */
#include <stdio.h>
#include <string.h>

#include "CRI/cft.h"
#include "CRI/sfx.h"
#include "CRI/sj.h"

#define SFXZ_MAX_HN 8
#define SFXZ_INVALID_Z 0x80000000
#define SFXZ_MAX_Z 0x7FFFFFFF

/* A function that makes the table for the Z buffer in place of the library's own two, from the
 * table that turns a sample into a 32-bit Z value. Nothing in this version sets one. The type is
 * that of the player's MwsfdMakeZTblCbFn in CRI's header for a later version (name inferred). */
typedef void (*SFXZ_MakeZTblFn)(Uint32 *orgtbl, Float32 znear, Float32 zfar, void *ztbl);

/* Z object */
struct SFXZ_OBJ {
    Sint32 used;               /* 0x00 */
    Sint32 zbit;               /* 0x04 output depth */
    SFX_TAGINF taginf;         /* 0x08 */
    SFX_TAGINF hdr;            /* 0x18 "ZMHDR" */
    SFX_TAGINF vfrm;           /* 0x28 "ZMVFRM" */
    Sint32 field_0x38;         /* 0x38 */
    Float32 znear;             /* 0x3C near plane */
    Float32 zfar;              /* 0x40 far plane */
    SFXZ_MakeZTblFn make_ztbl; /* 0x44 */
    Sint32 field_0x48;         /* 0x48 */
};
CHECK_SIZEOF(SFXZ_OBJ, 0x4C);

typedef struct {
    Sint32 cnt;                /* 0x00 objects in use */
    Sint32 zbuf_type;          /* 0x04 1: the Z buffer is linear */
    Sint32 nobj;               /* 0x08 */
    SFXZ_OBJ obj[SFXZ_MAX_HN]; /* 0x0C */
} SFXZ_WORK;
CHECK_SIZEOF(SFXZ_WORK, 0x26C);

/* A frame of ARGB macroblocks and the destination of a Z conversion, as the CFT library takes them
 * (names and members inferred). */
typedef struct {
    Uint8 *buf;        /* 0x00 */
    Sint32 width;      /* 0x04 */
    Sint32 height;     /* 0x08 */
    Sint32 field_0x0C; /* 0x0C always 0x40 */
} CFT_ARGBMB;
CHECK_SIZEOF(CFT_ARGBMB, 0x10);

typedef struct {
    Sint32 zfmt;       /* 0x00 see sfxcnv_CnvZbitToCft */
    void *buf;         /* 0x04 */
    Sint32 width;      /* 0x08 size of the output buffer */
    Sint32 height;     /* 0x0C */
    Sint32 src_width;  /* 0x10 size of the Z part of the frame */
    Sint32 src_height; /* 0x14 */
} CFT_ZDST;
CHECK_SIZEOF(CFT_ZDST, 0x18);

SFXZ_WORK sfxz_work;

static void sfxzmv_InitLibWork(void);
static SFXZ_OBJ *sfxzmv_SearchFreeHn(void);
static void sfxzmv_InitHn(SFXZ_OBJ *sfxz);
static void sfxzmv_SetTagGrp(SFXZ_OBJ *sfxz);
static void sfxzmv_GetZfrmInf(SFXZ_OBJ *sfxz, const Char8 *tag, const Char8 *endtag, Sint8 **ptr,
                              Sint32 *len);
static void sfxzmv_MakeCnvZTbl(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max, void *tbl);
static void sfxzmv_MakeOrgZ32Tbl(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max, Uint32 *tbl);
static void sfxzmv_MakeOrgZ32TblByCCIR(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max,
                                       Uint32 *tbl);
static void sfxzmv_MakeOrgZ32TblByDirect(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max,
                                         Uint32 *tbl);
static void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ_OBJ *sfxz, Uint32 *orgtbl, Uint16 *tbl);
static void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ_OBJ *sfxz, Uint32 *orgtbl, Uint32 *tbl);
static Bool sfxzmv_IsOkZclip(Float32 znear, Float32 zfar);
static void sfxcnv_CnvFrmZcmn(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf);
static void sfxcnv_CnvFrmYcc420plnToZ(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf);
static void sfxcnv_CnvFrmArgb8888mbToZ(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf);
static Sint32 sfxcnv_CnvZbitToCft(Sint32 zbit);

void SFXZ_Init(void) {
    sfxzmv_InitLibWork();
}

static void sfxzmv_InitLibWork(void) {
    memset(&sfxz_work, 0, sizeof(sfxz_work));
    sfxz_work.nobj = SFXZ_MAX_HN;
    SFXZ_SetZbufType(0);
}

void SFXZ_Finish(void) {}

/* Takes a Z object with an empty clip range and no table maker, or NULL when all are in use. */
SFXZ_OBJ *SFXZ_Create(void) {
    SFXZ_OBJ *sfxz;

    sfxz = sfxzmv_SearchFreeHn();
    if (sfxz == NULL) {
        return sfxz;
    }
    sfxzmv_InitHn(sfxz);
    sfxz_work.cnt++;
    sfxz->used = 1;
    return sfxz;
}

static SFXZ_OBJ *sfxzmv_SearchFreeHn(void) {
    SFXZ_OBJ *sfxz;
    Sint32 i;

    sfxz = sfxz_work.obj;
    for (i = 0; i < sfxz_work.nobj; i++) {
        if (sfxz->used == 0) {
            return sfxz;
        }
        sfxz++;
    }
    return NULL;
}

static void sfxzmv_InitHn(SFXZ_OBJ *sfxz) {
    sfxz->znear = 0.0f;
    sfxz->zfar = 0.0f;
    sfxz->make_ztbl = NULL;
    sfxz->field_0x48 = 0;
    sfxz->zbit = 0;
}

/* Releases the object. */
void SFXZ_Destroy(SFXZ_OBJ *sfxz) {
    if (sfxz == NULL) {
        return;
    }
    sfxz->used = 0;
    sfxz_work.cnt--;
}

/* Stores the stream's tag information and searches it for the "ZMHDR" and "ZMVFRM" sub-tags. */
void SFXZ_SetTagInf(SFXZ_OBJ *sfxz, Sint8 *tag_ptr, Sint32 tag_len) {
    sfxz->taginf.set = 1;
    sfxz->taginf.ptr = tag_ptr;
    sfxz->taginf.len = tag_len;
    sfxzmv_SetTagGrp(sfxz);
}

static void sfxzmv_SetTagGrp(SFXZ_OBJ *sfxz) {
    SJCK inf;
    SJCK out;

    if (sfxz->taginf.ptr == NULL) {
        sfxz->hdr.set = 1;
        sfxz->hdr.ptr = NULL;
        sfxz->hdr.len = 0;
        sfxz->vfrm.set = 1;
        sfxz->vfrm.ptr = NULL;
        sfxz->vfrm.len = 0;
    } else {
        inf.data = sfxz->taginf.ptr;
        inf.len = sfxz->taginf.len;
        SJ_SearchTag(&inf, "ZMHDR", "SFXINFE", &out);
        sfxz->hdr.set = 1;
        sfxz->hdr.ptr = out.data;
        sfxz->hdr.len = out.len;
        SJ_SearchTag(&inf, "ZMVFRM", "SFXINFE", &out);
        sfxz->vfrm.set = 1;
        sfxz->vfrm.ptr = out.data;
        sfxz->vfrm.len = out.len;
    }
}

/* The original Z range of frame index frmno: the second and third fields of its "ZMFDATA" entry,
 * which is frmno times the "ZMFSIZE" entry size into that tag. The whole range without a
 * "ZMFSIZE" tag. */
void SFXZ_GetZfrmRange(SFXZ_OBJ *sfxz, Sint32 frmno, Uint32 *zorg_min, Uint32 *zorg_max) {
    Sint8 *ptr;
    Sint32 len;
    Uint32 size;
    Uint32 zmf_no;
    Uint32 zmf_min;
    Uint32 zmf_max;

    sfxzmv_GetZfrmInf(sfxz, "ZMFSIZE", "SFXINFE", &ptr, &len);
    if (ptr == NULL) {
        *zorg_min = 0;
        *zorg_max = SFXZ_MAX_Z;
        return;
    }
    sscanf((Char8 *)ptr, "%lx", &size);
    sfxzmv_GetZfrmInf(sfxz, "ZMFDATA", "SFXINFE", &ptr, &len);
    if (ptr == NULL) {
        *zorg_min = SFXZ_MAX_Z;
        /* (sic) The original leaves *zorg_max unset here. */
#ifndef SHADOW_MATCHING
        *zorg_max = SFXZ_MAX_Z;
#endif
        return;
    }
    sscanf((Char8 *)ptr + size * frmno, "%lx %lx %lx", &zmf_no, &zmf_min, &zmf_max);
    *zorg_min = zmf_min;
    *zorg_max = zmf_max;
}

/* Looks for a tag in the "ZMVFRM" information. */
static void sfxzmv_GetZfrmInf(SFXZ_OBJ *sfxz, const Char8 *tag, const Char8 *endtag, Sint8 **ptr,
                              Sint32 *len) {
    SJCK inf;
    SJCK out;

    if (sfxz->vfrm.set != 1 || sfxz->vfrm.ptr == NULL) {
        *ptr = NULL;
        *len = 0;
    } else {
        inf.data = sfxz->vfrm.ptr;
        inf.len = sfxz->vfrm.len;
        SJ_SearchTag(&inf, tag, endtag, &out);
        *ptr = out.data;
        *len = out.len;
    }
}

/* The 32-bit Z of each 8-bit Z sample. */
static void sfxzmv_MakeOrgZ32Tbl(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max, Uint32 *tbl) {
    if (SFX_GetCcirFx() == 1) {
        sfxzmv_MakeOrgZ32TblByCCIR(sfxz, zorg_min, zorg_max, tbl);
    } else {
        sfxzmv_MakeOrgZ32TblByDirect(sfxz, zorg_min, zorg_max, tbl);
    }
}

/* The 32-bit Z of each of the 256 Z index values: 0 to 8 are the near end, 9 to 16 zorg_min, 17 to
 * 0xDF a linear ramp up to zorg_max, 0xE0 to 0xEF zorg_max and the rest the far end. A bound with
 * the invalid value counts as the far end. */
static void sfxzmv_MakeOrgZ32TblByDirect(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max,
                                         Uint32 *tbl) {
    Sint32 i;

    if (zorg_max == SFXZ_INVALID_Z) {
        zorg_max = SFXZ_MAX_Z;
    }
    if (zorg_min == SFXZ_INVALID_Z) {
        zorg_min = SFXZ_MAX_Z;
    }
    for (i = 0; i < 9; i++) {
        tbl[i] = 0;
    }
    for (i = 9; i < 17; i++) {
        tbl[i] = zorg_min;
    }
    if (zorg_min == zorg_max) {
        for (i = 17; i < 0xE0; i++) {
            tbl[i] = zorg_min;
        }
    } else {
        for (i = 17; i < 0xE0; i++) {
            tbl[i] = zorg_min + (i - 17) * ((zorg_max - zorg_min) / (0xE0 - 17));
        }
    }
    for (i = 0xE0; i < 0xF0; i++) {
        tbl[i] = zorg_max;
    }
    for (i = 0xF0; i < 0x100; i++) {
        tbl[i] = SFXZ_MAX_Z;
    }
}

/* The same for a luma in the CCIR601 range: 16 to 235 is stretched to 0 to 255 first. The ramp is
 * written out again, as in the PlayStation 2 release and in an unstripped PS2 binary of Sonic
 * Heroes. tbl has room for the two tables used on the way. */
static void sfxzmv_MakeOrgZ32TblByCCIR(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max,
                                       Uint32 *tbl) {
    Sint32 i;
    Uint8 *ytbl;
    Uint32 *ztbl;
    Sint32 z;

    ztbl = tbl + 0x100;
    ytbl = (Uint8 *)(ztbl + 0x100);
    for (i = 0; i <= 15; i++) {
        ytbl[i] = 0;
    }
    for (i = 16; i <= 235; i++) {
        ytbl[i] = (Uint8)(1.164f * (Float32)(i - 16));
    }
    for (i = 236; i <= 255; i++) {
        ytbl[i] = 255;
    }

    if (zorg_max == SFXZ_INVALID_Z) {
        zorg_max = SFXZ_MAX_Z;
    }
    if (zorg_min == SFXZ_INVALID_Z) {
        zorg_min = SFXZ_MAX_Z;
    }
    for (z = 0; z < 9; z++) {
        ztbl[z] = 0;
    }
    for (z = 9; z < 17; z++) {
        ztbl[z] = zorg_min;
    }
    if (zorg_min == zorg_max) {
        for (z = 17; z < 0xE0; z++) {
            ztbl[z] = zorg_min;
        }
    } else {
        for (z = 17; z < 0xE0; z++) {
            ztbl[z] = zorg_min + (z - 17) * ((zorg_max - zorg_min) / (0xE0 - 17));
        }
    }
    for (z = 0xE0; z < 0xF0; z++) {
        ztbl[z] = zorg_max;
    }
    for (z = 0xF0; z < 0x100; z++) {
        ztbl[z] = SFXZ_MAX_Z;
    }

    for (i = 0; i <= 255; i++) {
        tbl[i] = ztbl[ytbl[i]];
    }
}

/* Builds the Z conversion table for frame index frmno. */
void SFXZ_MakeCnvZTbl(SFXZ_OBJ *sfxz, Sint32 frmno, void *tbl) {
    Uint32 zorg_min;
    Uint32 zorg_max;

    SFXZ_GetZfrmRange(sfxz, frmno, &zorg_min, &zorg_max);
    sfxzmv_MakeCnvZTbl(sfxz, zorg_min, zorg_max, tbl);
}

/* The 256-entry conversion table at tbl (Uint16 or Uint32 by zbit) from the original 32-bit Z
 * values built at tbl + 0x400, or by the object's own table maker. */
static void sfxzmv_MakeCnvZTbl(SFXZ_OBJ *sfxz, Uint32 zorg_min, Uint32 zorg_max, void *tbl) {
    Uint32 *orgtbl;

    orgtbl = (Uint32 *)((Uint8 *)tbl + 0x400);
    memset(tbl, 0, 0x400);
    sfxzmv_MakeOrgZ32Tbl(sfxz, zorg_min, zorg_max, orgtbl);
    if (sfxz->make_ztbl == NULL) {
        if (sfxz->zbit == 16) {
            sfxzmv_MakeZ16TblFromOrgZ32(sfxz, orgtbl, (Uint16 *)tbl);
        } else {
            sfxzmv_MakeZ32TblFromOrgZ32(sfxz, orgtbl, (Uint32 *)tbl);
        }
    } else {
        sfxz->make_ztbl(orgtbl, sfxz->znear, sfxz->zfar, tbl);
    }
}

/* The 16-bit conversion table from the original Z values: the linear mapping keeps the upper bits,
 * the perspective mapping goes between the clip planes. (PS2 0x1BE750, which has only the linear
 * mapping and otherwise reports "E405241: sfxzmv_MakeZ16TblFromOrgZ32() is not support yet.") */
static void sfxzmv_MakeZ16TblFromOrgZ32(SFXZ_OBJ *sfxz, Uint32 *orgtbl, Uint16 *tbl) {
    Float32 znear;
    Float32 zfar;
    Float64 n;
    Float64 f;
    Float64 rcp;
    Float64 a;
    Float64 b;
    Float64 z;
    Float64 zbuf;
    Sint32 i;

    znear = sfxz->znear;
    zfar = sfxz->zfar;
    if (SFXZ_GetZbufType() == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = (Uint16)(orgtbl[i] >> 15);
        }
        return;
    }
    n = znear;
    f = zfar;
    rcp = 1.0 / (f - n);
    a = 65535.0 * f * rcp;
    b = f * (65535.0 * rcp * n);
    for (i = 0; i < 256; i++) {
        if (orgtbl[i] == 0) {
            orgtbl[i] = 1;
        }
        z = f * (Float64)orgtbl[i] / 2147483647.0;
        zbuf = a - b / z;
        tbl[i] = (Uint16)zbuf;
    }
}

/* The 32-bit conversion table, with a depth of 24 bits. */
static void sfxzmv_MakeZ32TblFromOrgZ32(SFXZ_OBJ *sfxz, Uint32 *orgtbl, Uint32 *tbl) {
    Float32 znear;
    Float32 zfar;
    Float64 n;
    Float64 f;
    Float64 rcp;
    Float64 a;
    Float64 b;
    Float64 z;
    Float64 zbuf;
    Sint32 i;

    znear = sfxz->znear;
    zfar = sfxz->zfar;
    if (SFXZ_GetZbufType() == 1) {
        for (i = 0; i < 256; i++) {
            tbl[i] = orgtbl[i] & 0x7FFFFF80;
            tbl[i] <<= 1;
        }
        return;
    }
    n = znear;
    f = zfar;
    rcp = 1.0 / (f - n);
    a = 16777215.0 * f * rcp;
    b = f * (16777215.0 * rcp * n);
    for (i = 0; i < 256; i++) {
        if (orgtbl[i] == 0) {
            orgtbl[i] = 1;
        }
        z = f * (Float64)orgtbl[i] / 2147483647.0;
        zbuf = a - b / z;
        tbl[i] = (Uint32)zbuf;
    }
}

/* Sets the clip planes that the perspective tables are made for. (PS2 0x1BE928) */
void SFXZ_SetZclip(SFXZ_OBJ *sfxz, Float32 znear, Float32 zfar) {
    if (sfxzmv_IsOkZclip(znear, zfar) != TRUE) {
        SFXLIB_Error(NULL, NULL, "E201314: SFXZ_SetZclip : zclip is invalid.");
    }
    sfxz->znear = znear;
    sfxz->zfar = zfar;
}

/* (PS2 0x1BE990) */
static Bool sfxzmv_IsOkZclip(Float32 znear, Float32 zfar) {
    Bool ret = TRUE;

    if (zfar <= znear) {
        ret = FALSE;
    }
    if (zfar - znear < -14.0f) {
        ret = FALSE;
    }
    return ret;
}

/* (PS2 0x1BE9D8) */
Bool SFXZ_IsSetZclip(SFXZ_OBJ *sfxz) {
    Bool ret = TRUE;

    if (sfxz->znear == 0.0f && sfxz->zfar == 0.0f) {
        ret = FALSE;
    }
    return ret;
}

void SFXZ_SetZbufType(Sint32 type) {
    sfxz_work.zbuf_type = type;
}

Sint32 SFXZ_GetZbufType(void) {
    return sfxz_work.zbuf_type;
}

/* (PS2 0x1BEA28) */
void SFX_CnvFrmZ16(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf) {
    SFX_SetZbit(sfx, 16);
    sfxcnv_CnvFrmZcmn(sfx, frm, 16, buf);
}

/* (PS2 0x1BEA78) */
void SFX_CnvFrmZ24(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf) {
    SFX_SetZbit(sfx, 24);
    sfxcnv_CnvFrmZcmn(sfx, frm, 24, buf);
}

/* (PS2 0x1BEAC8) */
void SFX_CnvFrmZ32(SFX_OBJ *sfx, SFX_SRCFRM *frm, void *buf) {
    SFX_SetZbit(sfx, 32);
    sfxcnv_CnvFrmZcmn(sfx, frm, 32, buf);
}

/* (PS2 0x1BEB18) */
static void sfxcnv_CnvFrmZcmn(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf) {
    if (sfx->compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    if (SFXZ_IsSetZclip(sfx->sfxz) != TRUE) {
        SFXLIB_Error(sfx, frm, "E201315: sfxcnv_CnvFrmZcmn : zclip is not set.");
        return;
    }
    switch (frm->frmfmt) {
    case SFX_FRMFMT_PLN_YCC420:
        sfxcnv_CnvFrmYcc420plnToZ(sfx, frm, zbit, buf);
        break;
    case SFX_FRMFMT_MB_ARGB8888:
        sfxcnv_CnvFrmArgb8888mbToZ(sfx, frm, zbit, buf);
        break;
    default:
        SFXLIB_Error(sfx, frm, "E201191: SFX_CnvFrmZcmn : frmfmt is not support.");
        break;
    }
}

/* Converts the Z part of a planar frame, the lower half of each plane. The version of the library
 * in an unstripped PS2 binary of Sonic Heroes calls CFT_Ycc420plnToZ16 or CFT_Ycc420plnToZ32 with
 * the two records once the table is made. The PlayStation 2 release of this game has no such calls
 * and only fills in the records, so this follows it. (PS2 0x1BEC48) */
static void sfxcnv_CnvFrmYcc420plnToZ(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf) {
    CFT_YCC420PLN src;
    CFT_ZDST dst;
    Sint32 half;

    half = frm->pln[0].pitch * frm->pln[0].height / 2;
    src.y = frm->pln[0].buf + half;
    src.cb = frm->pln[1].buf + half / 2;
    src.cr = frm->pln[2].buf + half / 2;
    src.ywidth = frm->pln[0].pitch;
    src.cbwidth = frm->pln[1].pitch;
    src.crwidth = frm->pln[2].pitch;
    src.field_0x18[0] = 0;

    dst.width = sfx->outbuf_width != 0 ? sfx->outbuf_width : frm->pln[0].pitch;
    dst.height = sfx->outbuf_height != 0 ? sfx->outbuf_height : frm->pln[0].height / 2;
    dst.zfmt = sfxcnv_CnvZbitToCft(zbit);
    dst.buf = buf;
    dst.src_width = frm->pln[0].pitch;
    dst.src_height = frm->pln[0].height / 2;

    switch (zbit) {
    case 16:
        SFX_MakeTable(sfx, frm, SFX_TBL_Z16);
        break;
    case 32:
        SFX_MakeTable(sfx, frm, SFX_TBL_Z32);
        break;
    }
}

/* The same for an ARGB frame stored in macroblocks, for which only the 32-bit table is made.
 * (PS2 0x1BEDB0) */
static void sfxcnv_CnvFrmArgb8888mbToZ(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 zbit, void *buf) {
    CFT_ARGBMB src;
    CFT_ZDST dst;

    src.buf = frm->pln[0].buf;
    src.width = frm->pln[0].pitch;
    src.height = frm->pln[0].height;
    src.field_0x0C = 0x40;

    dst.width = sfx->outbuf_width != 0 ? sfx->outbuf_width : frm->pln[0].pitch;
    dst.height = sfx->outbuf_height != 0 ? sfx->outbuf_height : frm->pln[0].height / 2;
    dst.zfmt = sfxcnv_CnvZbitToCft(zbit);
    dst.buf = buf;
    dst.src_width = frm->pln[0].pitch;
    dst.src_height = frm->pln[0].height / 2;

    switch (zbit) {
    case 16:
        break;
    case 32:
        SFX_MakeTable(sfx, frm, SFX_TBL_Z32);
        break;
    }
}

/* The CFT library's number for a Z depth. (PS2 0x1BEEB0) */
static Sint32 sfxcnv_CnvZbitToCft(Sint32 zbit) {
    Sint32 ret;

    switch (zbit) {
    case 16:
        ret = 1;
        break;
    case 24:
        ret = 2;
        break;
    case 32:
        ret = 3;
        break;
    default:
        SFXLIB_Error(NULL, NULL, "E201313: sfxcnv_CnvZbitToCft : zbit is invalid.");
        ret = 0;
        break;
    }
    return ret;
}

/* (PS2 0x1BEF10; name inferred) */
void SFX_SetZbit(SFX_OBJ *sfx, Sint32 zbit) {
    sfx->sfxz->zbit = zbit;
}
