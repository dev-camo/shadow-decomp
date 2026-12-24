/* CRI SFX (sfx_cnv.c): converts a frame with the functions that are set in the handle. Depending on
 * the composition a table is made first (luma range, alpha or colour adjustment), and the alpha
 * part is converted on its own.
 *
 * This game does not use SFX_MakeTblZ16, SFX_MakeTblZ32 and SFX_SetCnvFrmWork; only their messages
 * are left.
 *
 * The names of SFX_CnvFrmByCbFunc, sfxcnv_ExecCnvFrmByCbFunc, sfxcnv_MakeDstBufInf and the
 * functions that set something in the handle are known from Xenoblade Chronicles. Those of
 * SFX_MakeCftDstBuf (after SFX_Make2PlaneCftDstBuf there), sfxcnv_MakeAlp3110Tbl and
 * sfxcnv_MakeAlp3211Tbl are inferred, and so are those marked that way below. */
#include <string.h>

#include "CRI/sfx.h"
#include "CRI/sud.h"

static void sfxcnv_ClipFrm(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 x, Sint32 y, Sint32 width,
                           Sint32 height);
static void sfxcnv_SetBottomUpFrm(SFX_FRM *frm);
Bool sfxcnv_IsCnvUpHalf(SFX_OBJ *sfx);
Sint32 SFX_DecideTableAlph3(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_MakeTable(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 tbl);
static Bool sfxcnv_IsNeedUpdateTbl(SFX_OBJ *sfx, Sint32 tbl);
static void sfxcnv_MakeCnvZTbl(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_MakeAlpFull(SFX_OBJ *sfx);
static void sfxcnv_MakeAlpLumiTbl(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_MakeAlp3110Tbl(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_MakeAlp3211Tbl(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_MakeColAdjTbl(SFX_OBJ *sfx);
static void sfxcnv_ExecCnvFrmByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst, Bool usetbl);
static Bool sfxcnv_IsDivField(SFX_OBJ *sfx, SFX_SRCFRM *frm);
static void sfxcnv_ExecCnvUpHalfByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst);
static void sfxcnv_MakeDstBufInf(SFX_OBJ *sfx, SFX_SRCFRM *frm, Uint8 *buf, SFX_FRM *dst,
                                 Sint32 no);

/* Cuts the frame down to the part that is converted. (PS2 0x1BC878; name inferred) */
static void sfxcnv_ClipFrm(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 x, Sint32 y, Sint32 width,
                           Sint32 height) {
    frm->width = width;
    frm->height = height;
    SFX_ShiftYccPtrByPix(frm, x, y);
}

/* Starts the output at its last row and runs it upwards. (PS2 0x1BC8A8; name inferred) */
static void sfxcnv_SetBottomUpFrm(SFX_FRM *frm) {
    frm->pln[0].buf += frm->pln[0].pitch * (frm->pln[0].height - 1);
    frm->pln[0].pitch = -frm->pln[0].pitch;
}

/* Whether the mode keeps the picture in the upper half of the frame, so the output is half as
 * high. */
Bool sfxcnv_IsCnvUpHalf(SFX_OBJ *sfx) {
    Bool uphalf;

    switch (sfx->compo) {
    case SFX_COMPO_OPAQ:
    case SFX_COMPO_ALPHLUMI:
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPH3110:
    case SFX_COMPO_ALPH3211:
    case SFX_COMPO_0x71:
    case SFX_COMPO_0xF1:
    case SFX_COMPO_0x111:
    case SFX_COMPO_COLADJ:
        uphalf = FALSE;
        break;
    case SFX_COMPO_ALPHFULL:
    case SFX_COMPO_Z:
        uphalf = TRUE;
        break;
    default:
        SFXLIB_Error(NULL, NULL, "E201312: sfxcnv_IsCnvUpHalf : compo is invalid.");
        uphalf = FALSE;
        break;
    }
    return uphalf;
}

/* The alpha table of the modes with three alpha values. */
Sint32 SFX_DecideTableAlph3(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    Sint32 tbl;

    if (sfx->compo == SFX_COMPO_ALPH3110) {
        tbl = SFX_TBL_ALP3110;
    } else if (sfx->compo == SFX_COMPO_ALPH3211) {
        tbl = SFX_TBL_ALP3211;
    } else if (frm->fxtype == SFX_COMPO_ALPH3110) {
        tbl = SFX_TBL_ALP3110;
    } else if (frm->fxtype == SFX_COMPO_ALPH3211) {
        tbl = SFX_TBL_ALP3211;
    } else {
        tbl = SFX_TBL_ALP3211;
    }
    return tbl;
}

void SFX_MakeTable(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 tbl) {
    sfxcnv_MakeTable(sfx, frm, tbl);
}

/* Builds the conversion table in buf[0] unless it is there already. */
static void sfxcnv_MakeTable(SFX_OBJ *sfx, SFX_SRCFRM *frm, Sint32 tbl) {
    if (sfxcnv_IsNeedUpdateTbl(sfx, tbl) != TRUE) {
        return;
    }
    sfx->tblptn = tbl;
    switch (tbl) {
    case SFX_TBL_Z16:
    case SFX_TBL_Z32:
        sfxcnv_MakeCnvZTbl(sfx, frm);
        break;
    case SFX_TBL_ALP_LUMI:
        sfxcnv_MakeAlpLumiTbl(sfx, frm);
        break;
    case SFX_TBL_ALP3110:
        sfxcnv_MakeAlp3110Tbl(sfx, frm);
        break;
    case SFX_TBL_ALP3211:
        sfxcnv_MakeAlp3211Tbl(sfx, frm);
        break;
    case SFX_TBL_COLADJ:
        sfxcnv_MakeColAdjTbl(sfx);
        break;
    case SFX_TBL_LUMI:
        sfxcnv_MakeAlpFull(sfx);
        break;
    case 0:
    case 3:
    case SFX_TBL_NONE:
    default:
        SFXLIB_Error(sfx, frm, "E201311: sfxcnv_MakeTable : compo is not support.");
        break;
    }
}

/* SFX_TBL_NONE disables the tables. The table for an alpha from the luma also depends on the
 * current ramp settings, and the Z tables are built for each frame. */
static Bool sfxcnv_IsNeedUpdateTbl(SFX_OBJ *sfx, Sint32 tbl) {
    Sint32 current = sfx->tblptn;
    Bool need = TRUE;

    if (current == SFX_TBL_NONE) {
        return FALSE;
    }
    if (current == tbl) {
        switch (tbl) {
        case SFX_TBL_ALP_LUMI:
            if (SFXA_IsNeedUpdateLumiTbl(sfx->sfxa) != TRUE) {
                need = FALSE;
            }
            break;
        case SFX_TBL_LUMI:
        case SFX_TBL_ALP3110:
        case SFX_TBL_ALP3211:
        case SFX_TBL_COLADJ:
            need = FALSE;
            break;
        case 0:
        case SFX_TBL_Z16:
        case SFX_TBL_Z24:
        case SFX_TBL_NONE:
        default:
            break;
        }
    }
    return need;
}

/* (PS2 0x1BCC40; name inferred. An unstripped PS2 binary of Sonic Heroes has a function for each
 * depth, sfxcnv_MakeZ16Tbl and sfxcnv_MakeZ32Tbl.) */
static void sfxcnv_MakeCnvZTbl(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    SFXZ_MakeCnvZTbl(sfx->sfxz, frm->frmno, sfx->buf[0]);
}

static void sfxcnv_MakeAlpFull(SFX_OBJ *sfx) {
    SFXCNV_MakeCcirFromY(sfx->buf[0]);
}

/* Luma range expansion: 0 below 16, 1.164 times the distance from 16 up to 235, 255 above. */
void SFXCNV_MakeCcirFromY(Uint8 *tbl) {
    Sint32 i;

    for (i = 0; i <= 15; i++) {
        tbl[i] = 0;
    }
    for (i = 16; i <= 235; i++) {
        tbl[i] = (Uint8)(1.164f * (Float32)(i - 16));
    }
    for (i = 236; i <= 255; i++) {
        tbl[i] = 255;
    }
}

static void sfxcnv_MakeAlpLumiTbl(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    SFXA_MakeAlpLumiTbl(sfx->sfxa, frm->frmno, sfx->buf[0]);
}

static void sfxcnv_MakeAlp3110Tbl(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    SFXA_MakeAlp3110Tbl(sfx->sfxa, frm->frmno, sfx->buf[0]);
}

static void sfxcnv_MakeAlp3211Tbl(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    SFXA_MakeAlp3211Tbl(sfx->sfxa, frm->frmno, sfx->buf[0]);
}

static void sfxcnv_MakeColAdjTbl(SFX_OBJ *sfx) {
    Uint8 *tbl;

    tbl = sfx->buf[0];
    if (sfx->tblfn != NULL) {
        sfx->tblfn(tbl);
    }
}

/* (PS2 0x1BCDB8) */
void SFX_MakeTblZ16(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    if (SFXZ_IsSetZclip(sfx->sfxz) != TRUE) {
        SFXLIB_Error(sfx, frm, "E202282: SFX_MakeTblZ16 : zclip is not set.");
        return;
    }
    SFX_SetZbit(sfx, 16);
    sfxcnv_MakeCnvZTbl(sfx, frm);
}

/* (PS2 0x1BCE30) */
void SFX_MakeTblZ32(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    if (SFXZ_IsSetZclip(sfx->sfxz) != TRUE) {
        SFXLIB_Error(sfx, frm, "E202281: SFX_MakeTblZ32 : zclip is not set.");
        return;
    }
    SFX_SetZbit(sfx, 32);
    sfxcnv_MakeCnvZTbl(sfx, frm);
}

void SFX_SetCnvFrmCbFunc(SFX_OBJ *sfx, SFX_CNVFN fn) {
    sfx->cnvfn = fn;
}

void SFX_SetCopyAlphaCbFunc(SFX_OBJ *sfx, SFX_CNVFN fn) {
    sfx->alpfn = fn;
}

void SFX_SetMakeLumiTableCbFunc(SFX_OBJ *sfx, SFXA_MakeLumiFn fn) {
    sfx->sfxa->make_lumi = fn;
}

void SFX_SetMakeAlp3TableCbFunc(SFX_OBJ *sfx, SFXA_MakeAlp3Fn fn) {
    sfx->sfxa->make_alp3211 = fn;
}

void SFX_SetMakeAlp3110TableCbFunc(SFX_OBJ *sfx, SFXA_MakeAlp3Fn fn) {
    sfx->sfxa->make_alp3110 = fn;
}

void SFX_SetMakeColAdjTableCbFunc(SFX_OBJ *sfx, SFX_TBLFN fn) {
    sfx->tblfn = fn;
}

/* Converts the frame into dst, after building the table that the mode needs. The message
 * gives another name, sfxcnv_ChkCompoByCbFunc, but it is this function's own: the PlayStation 2
 * release, which does not expand functions, has it here as well (0x1BCEF0). */
void SFX_CnvFrmByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst) {
    Sint32 compo;

    compo = sfx->compo;
    if (compo == SFX_COMPO_AUTO) {
        sfx->compo = SFXINF_GetStmInf(frm, "COMPO");
    }
    /* The switch uses the value from before the lookup. SFX_COMPO_AUTO is reported as
     * unsupported even if the lookup just filled in sfx->compo. */
    switch (compo) {
    case SFX_COMPO_OPAQ:
        if (frm->coladj != TRUE) {
            sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, FALSE);
            break;
        }
        /* fall through */
    case SFX_COMPO_COLADJ:
        SFX_MakeTable(sfx, frm, SFX_TBL_COLADJ);
        sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, TRUE);
        break;
    case SFX_COMPO_ALPHFULL:
        SFX_MakeTable(sfx, frm, SFX_TBL_LUMI);
        sfxcnv_ExecCnvUpHalfByCbFunc(sfx, frm, dst);
        break;
    case SFX_COMPO_ALPHLUMI:
        SFX_MakeTable(sfx, frm, SFX_TBL_ALP_LUMI);
        sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, TRUE);
        break;
    case SFX_COMPO_ALPH3:
    case SFX_COMPO_ALPH3110:
    case SFX_COMPO_ALPH3211:
        SFX_MakeTable(sfx, frm, SFX_DecideTableAlph3(sfx, frm));
        sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, TRUE);
        break;
    case SFX_COMPO_Z:
        sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, FALSE);
        break;
    case SFX_COMPO_0x71:
    case SFX_COMPO_0xF1:
    case SFX_COMPO_0x111:
    default:
        SFXLIB_Error(sfx, frm, "E4111902: sfxcnv_ChkCompoByCbFunc : compo is not support.");
        break;
    }
}

/* Converts the frame into dst with the function registered by SFX_SetCnvFrmCbFunc. With usetbl set
 * it hands that function the table in buf[0]. (PS2 0x1BD148) */
static void sfxcnv_ExecCnvFrmByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst, Bool usetbl) {
    SFX_CNVARG arg;
    SFX_FRM src;

    memset(&src, 0, sizeof(SFX_FRM));
    sfxcnv_MakeCftSrcBuf(sfx, frm, &src);
    if (usetbl == TRUE) {
        arg.tbl = sfx->buf[0];
    } else {
        arg.tbl = NULL;
    }
    arg.work = sfx->work;
    if (sfx->outbuf_height == 0) {
        arg.height = frm->height;
    } else {
        arg.height = sfx->outbuf_height;
    }

    if (sfxcnv_IsDivField(sfx, frm) == TRUE) {
        arg.split = 1;
    } else {
        arg.split = 0;
    }

    if (SFX_GetCnvBottomUp(sfx) == 1) {
        sfxcnv_SetBottomUpFrm(dst);
    }
    if (sfx->cnvfn != NULL) {
        sfx->cnvfn(&src, dst, &arg);
    }
}

/* Whether the picture is split into its two fields. No picture is while sfxcnv_forcesplit is 1.
 * Otherwise the handle decides (split_field); with -1, the default, the user data does.
 *
 * Matching workaround: the function and its name are inferred. Written out in
 * sfxcnv_ExecCnvFrmByCbFunc, the only caller, the code gives that function more than 30 statements,
 * and SFX_CnvFrmByCbFunc then calls it where the original has it inlined. The PlayStation 2 and
 * Xbox releases do not split pictures here. Revisit if a release that does shows the function. */
static Bool sfxcnv_IsDivField(SFX_OBJ *sfx, SFX_SRCFRM *frm) {
    Bool divfield;

    if (SFX_GetForceSplitField() == 1) {
        return FALSE;
    }
    switch (SFX_GetSplitField(sfx)) {
    case -1:
        divfield = FALSE;
        if (frm->usrdat != NULL && SUD_AnalyTypeDivField(frm->usrdat, frm->usrsiz) == TRUE &&
            SFX_GetProgOut(sfx) == 0) {
            divfield = TRUE;
        }
        break;
    case 0:
        divfield = FALSE;
        break;
    case 1:
        divfield = TRUE;
        break;
    default:
        divfield = FALSE;
        break;
    }
    return divfield;
}

/* Fills out the planes of the frame the converters read. */
void sfxcnv_MakeCftSrcBuf(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *out) {
    Sint32 frmfmt;

    frmfmt = frm->frmfmt;
    switch (frmfmt) {
    /* The two macroblock formats have the same code twice, as in the original (0x12C bytes); one
     * shared case compiles to 0xF4. */
    case SFX_FRMFMT_MB_YCC420:
        out->frmfmt = 1;
        out->pln[0].buf = frm->pln[0].buf;
        out->pln[0].width = frm->width;
        out->pln[0].height = frm->pln[0].height;
        out->pln[0].pitch = frm->pln[0].pitch;
        break;
    case SFX_FRMFMT_MB_ARGB8888:
        out->frmfmt = 1;
        out->pln[0].buf = frm->pln[0].buf;
        out->pln[0].width = frm->width;
        out->pln[0].height = frm->pln[0].height;
        out->pln[0].pitch = frm->pln[0].pitch;
        break;
    case SFX_FRMFMT_PLN_YCC420:
        out->frmfmt = 3;
        out->pln[0].buf = frm->pln[0].buf;
        out->pln[0].width = frm->width;
        out->pln[0].height = frm->pln[0].height;
        out->pln[0].pitch = frm->pln[0].pitch;
        out->pln[1].buf = frm->pln[1].buf;
        out->pln[1].width = frm->width / 2;
        out->pln[1].height = frm->pln[1].height;
        out->pln[1].pitch = frm->pln[1].pitch;
        out->pln[2].buf = frm->pln[2].buf;
        out->pln[2].width = frm->width / 2;
        out->pln[2].height = frm->pln[2].height;
        out->pln[2].pitch = frm->pln[2].pitch;
        break;
    default:
        SFXLIB_Error(sfx, frm, "E4111901: sfxcnv_MakeCftSrcBuf : frame format is invalid.");
        break;
    }
}

/* Converts a frame with the picture in the upper half and the alpha part in the lower one.
 * (PS2 0x1BD340; name inferred) */
static void sfxcnv_ExecCnvUpHalfByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst) {
    sfxcnv_ExecCnvFrmByCbFunc(sfx, frm, dst, FALSE);
    sfxcnv_ExecCopyAlphaByCbFunc(sfx, frm, dst);
}

/* Converts the alpha part of the frame, which follows the picture in the planes, with the
 * function registered by SFX_SetCopyAlphaCbFunc. */
void sfxcnv_ExecCopyAlphaByCbFunc(SFX_OBJ *sfx, SFX_SRCFRM *frm, SFX_FRM *dst) {
    SFX_CNVARG arg;
    SFX_FRM src;
    SFX_FRM alp;
    Sint32 frmfmt;
    Sint32 area;
    Sint32 half;

    /* (sic) The original hands the function an unset alp for every format but the planar one. */
#ifndef SHADOW_MATCHING
    alp = *dst;
#endif
    sfxcnv_MakeCftSrcBuf(sfx, frm, &src);
    frmfmt = frm->frmfmt;
    switch (frmfmt) {
    case SFX_FRMFMT_PLN_YCC420:
        area = src.pln[0].pitch * src.pln[0].height;
        half = area / 2;
        src.pln[0].buf += half;
        src.pln[1].buf += half / 2;
        src.pln[2].buf += half / 2;
        alp.pln[0].buf = dst->pln[0].buf;
        alp.pln[0].width = dst->pln[0].width;
        alp.pln[0].height = dst->pln[0].height;
        if (sfx->outbuf_width == 0) {
            alp.pln[0].pitch = src.pln[0].width * 4;
        } else if (sfx->unit_width == 0 && sfx->pixel_size != 0) {
            alp.pln[0].pitch = sfx->outbuf_width / sfx->pixel_size;
        } else {
            alp.pln[0].pitch = sfx->outbuf_width;
        }
        break;
    /* Matching workaround: the two macroblock formats have separate cases, and the format is read
     * into a local first, as in sfxcnv_MakeCftSrcBuf, whose separate cases the original's jump
     * targets show. Both forms leave this code unchanged, but they give the function 31 statements,
     * one more than -inline auto admits; with merged cases or without the local,
     * SFX_CnvFrmByCbFunc inlines it instead of calling it as the original does (1134 words instead
     * of 1065). A named local for the offset of planes 1 and 2 adds a statement too, but changes 9
     * words of this function. The PlayStation 2 release (0x1BD390) describes the output for these
     * formats as for the planar one; here alp stays unset. Revisit if the original's cases for them
     * are found. */
    case SFX_FRMFMT_MB_YCC420:
        break;
    case SFX_FRMFMT_MB_ARGB8888:
        break;
    default:
        SFXLIB_Error(sfx, frm, "E4011801: sfxcnv_ExecCopyAlphaByCbFunc : frame format is invalid.");
        break;
    }
    if (SFX_GetCcirFx() == 1) {
        arg.tbl = sfx->buf[0];
    } else {
        arg.tbl = NULL;
    }
    if (sfx->alpfn != NULL) {
        sfx->alpfn(&src, &alp, &arg);
    }
}

void SFX_SetBytePerPixelOutBuf(SFX_OBJ *sfx, Sint32 pixel_size) {
    sfx->pixel_size = pixel_size;
}

/* Crops the frame and describes the output buffer as the first plane of dst. */
void SFX_MakeCftDstBuf(SFX_OBJ *sfx, SFX_SRCFRM *frm, Uint8 *buf, SFX_FRM *dst, Sint32 x, Sint32 y,
                       Sint32 width, Sint32 height) {
    sfxcnv_ClipFrm(sfx, frm, x, y, width, height);
    sfxcnv_MakeDstBufInf(sfx, frm, buf, dst, 0);
    dst->frmfmt = 1;
}

/* Describes one plane of the output. (PS2 0x1BD568) */
static void sfxcnv_MakeDstBufInf(SFX_OBJ *sfx, SFX_SRCFRM *frm, Uint8 *buf, SFX_FRM *dst,
                                 Sint32 no) {
    Sint32 pitch;

    dst->pln[no].buf = buf;
    dst->pln[no].width = frm->width;
    if (sfxcnv_IsCnvUpHalf(sfx) == TRUE) {
        dst->pln[no].height = frm->height / 2;
    } else {
        dst->pln[no].height = frm->height;
    }
    if (sfx->outbuf_width == 0) {
        pitch = frm->width;
    } else if (sfx->unit_width == 0 && sfx->pixel_size != 0) {
        pitch = sfx->outbuf_width / sfx->pixel_size;
    } else {
        pitch = sfx->outbuf_width;
    }
    dst->pln[no].pitch = pitch;
}

/* Divides a work area into the buffers that the conversion of frames of the given size and mode
 * needs. Unused in this game. (PS2 0x1BD610; name inferred) */
void SFX_SetCnvFrmWork(SFX_OBJ *sfx, Sint32 width, Sint32 height, Sint32 compo, void *work,
                       Sint32 wsize) {
    Sint32 size[3];
    Uint32 addr;

    if (wsize < SFX_CalcCnvFrmWorkSize(width, height, compo, &size[0], &size[1], &size[2])) {
        SFXLIB_Error(NULL, NULL, "E5022301: cnvfrm work is short.");
        return;
    }
    sfx->cnvwork = work;
    sfx->cnvwsize = wsize;
    addr = (Uint32)work;
    if (size[0] != 0) {
        addr = (addr + 0x1F) & ~0x1F;
        sfx->cnvbuf[0].ptr = (Uint8 *)addr;
        sfx->cnvbuf[0].size = size[0];
        addr += size[0];
    } else {
        sfx->cnvbuf[0].ptr = NULL;
        sfx->cnvbuf[0].size = 0;
    }
    if (size[1] != 0) {
        addr = (addr + 0x1F) & ~0x1F;
        sfx->cnvbuf[1].ptr = (Uint8 *)addr;
        sfx->cnvbuf[1].size = size[1];
        addr += size[1];
    } else {
        sfx->cnvbuf[1].ptr = NULL;
        sfx->cnvbuf[1].size = 0;
    }
    if (size[2] != 0) {
        addr = (addr + 0x1F) & ~0x1F;
        sfx->cnvbuf[2].ptr = (Uint8 *)addr;
        sfx->cnvbuf[2].size = size[2];
    } else {
        sfx->cnvbuf[2].ptr = NULL;
        sfx->cnvbuf[2].size = 0;
    }
}

/* The size of the work area, with the slack for rounding the three buffers up to 32 bytes.
 * (PS2 0x1BD720; name inferred) */
Sint32 SFX_CalcCnvFrmWorkSize(Sint32 width, Sint32 height, Sint32 compo, Sint32 *size0,
                              Sint32 *size1, Sint32 *size2) {
    Sint32 siz0;
    Sint32 siz1;
    Sint32 siz2;

    siz0 = (height + 1) * 8;
    switch (compo) {
    case SFX_COMPO_AUTO:
    case SFX_COMPO_ALPH3:
        siz1 = width * height;
        siz2 = width * height;
        break;
    case SFX_COMPO_ALPHLUMI:
        siz1 = width * height;
        siz2 = 0;
        break;
    default:
        siz1 = 0;
        siz2 = 0;
        break;
    }
    *size0 = siz0;
    *size1 = siz1;
    *size2 = siz2;
    return siz0 + siz1 + siz2 + 3 * 0x1F;
}
