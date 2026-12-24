/* CRI Sofdec MW player frame converter front end (mwsfdsfx.c): the conversion of a player frame
 * into the converter's source frame, the additional-info (tag) stream, and the converter's
 * creation and settings.
 *
 * Names follow the RE4 GameCube decompilation of the same file. This version differs from it: the
 * file starts with a generic conversion helper (fn_80403520) and its whole-frame entry
 * (fn_804035A8), the frame conversion reads the Sofdec header table itself, and several of RE4's
 * accessors are absent.
 *
 * The final four functions cover the converter work size, shutdown, error callback and
 * startup. The names of mwsfsfx_SfxErrCbFn and MWSFSFX_Init follow the same file in RE4.
 *
 * Most static functions exist only as inline expansions here. The PlayStation 2 release
 * (SLUS-21261) has the same Sofdec version compiled without automatic inlining and keeps them as
 * functions of their own; "PS2" at the end of a comment gives the address there. The names of
 * mwsftag_IsPlayM1V, mwsfsfx_SetSfxBufInf and MWSFSFX_Finish are from an unstripped PS2 binary of
 * Sonic Heroes. That game has an older version of this file with these functions in the same order.
 * mwsfsfx_GetFrmFxType, mwsfsfx_IsFrmHdrCcs and mwsfsfx_SetYccPlanes have inferred names.
 *
 * The original object also held player functions the linker removed. Their error texts remain in
 * .rodata between the surviving functions' texts, which fixes the order of the definitions below;
 * the stand-ins that reproduce them are marked.
 */
#include <stddef.h>
#include <string.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/sud.h"

/* Converts the part (x, y, width, height) of the player frame into buf with the converter cnvfn
 * (registered with SFX_SetCnvFrmCbFunc first), the way the converter library's frame conversion
 * entries do. */
void fn_80403520(MWPLY mwply, MWS_FRM *frm, Uint8 *buf, SFX_CNVFN cnvfn, Sint32 x, Sint32 y,
                 Sint32 width, Sint32 height) {
    SFX_SRCFRM src;
    SFX_FRM dst;
    SFX_OBJ *sfx;

    sfx = mwply->sfx;
    MWSFSFX_CnvFrmInfToSfx(mwply, frm, &src);
    SFX_MakeCftDstBuf(sfx, &src, buf, &dst, x, y, width, height);
    SFX_SetCnvFrmCbFunc(sfx, cnvfn);
    SFX_CnvFrmByCbFunc(sfx, &src, &dst);
}

/* Converts the whole player frame into buf with cnvfn. */
void fn_804035A8(MWPLY mwply, MWS_FRM *frm, Uint8 *buf, SFX_CNVFN cnvfn) {
    fn_80403520(mwply, frm, buf, cnvfn, 0, 0, frm->width, frm->height);
}

/* Matching workaround: stand-ins for functions of the original file that the linker removed
 * (mwPlyFxGetCompoMode, mwPlyGetCnvBottomUp, mwPlySetCnvBottomUp, MWSFD_MakeTblZ32 and
 * MWSFD_MakeTblZ16, mwPlyAttachAddInfBuf, then mwPlyFxGetOutZoffset, mwPlyFxSetOutZoffset,
 * mwPlyFxGetOutZscale, mwPlyFxSetOutZscale, mwPlyFxGetOutBufPitchHeight, mwPlyFxSetCompoMode,
 * mwPlyFxCnvFrmZ32 and mwPlyFxCnvFrmZ16). Only their error texts are known, from the literals
 * that stay in .rodata at their positions; the bodies are not the original's. Never called.
 * Revisit when the stripped code is known. */
static void mwsfsfx_StrippedFxGetCompoMode(void) {
    MWSFSVM_Error("E2011915: mwPlyFxGetCompoMode: handle is invalid.");
}

static void mwsfsfx_StrippedGetCnvBottomUp(void) {
    MWSFSVM_Error("E404011: mwPlyGetCnvBottomUp: handle is invalid.");
}

static void mwsfsfx_StrippedSetCnvBottomUp(void) {
    MWSFSVM_Error("E404010: mwPlySetCnvBottomUp: handle is invalid.");
}

static void mwsfsfx_StrippedMakeTblZ32(void) {
    MWSFSVM_Error("E202285: MWSFD_MakeTblZ32: handle is invalid.");
    MWSFSVM_Error("E202286: MWSFD_MakeTblZ32: getfrm is failed.");
}

static void mwsfsfx_StrippedMakeTblZ16(void) {
    MWSFSVM_Error("E202283: MWSFD_MakeTblZ16: handle is invalid.");
    MWSFSVM_Error("E202284: MWSFD_MakeTblZ16: getfrm is failed.");
}

static void mwsfsfx_StrippedAttachAddInfBuf(SJCK *ck) {
    SJCK out;

    SJ_SearchTag(ck, "SFXINFS", "SFXINFE", &out);
    MWSFSVM_Error("W2121001 : mwPlyAttachAddInfBuf(): bufsize is short.");
}

/* MPEG-only files have no additional-info stream. (PS2 0x1A1200) */
static inline Bool mwsftag_IsPlayM1V(MWPLY mwply) {
    return mwply->prm.mode == MWSFD_FTYPE_MPV;
}

/* Reads the tag block ("CRITAGS" to "CRITAGE") out of the additional-info stream. */
static void mwsftag_GetAinfFromSj(MWPLY mwply) {
    SJCK ck;
    SJCK out;
    SJCK rd;
    SJ sj;
    Sint32 ndata;

    sj = mwply->ainf_sj;
    ndata = SJ_GetNumData(sj, SJ_LIN_DATA);
    if (ndata == 0) {
        mwply->tag_ptr = NULL;
        mwply->tag_size = 0;
        mwply->tag_flg = 1;
        return;
    }
    ck.data = mwply->ainf_buf;
    ck.len = ndata;
    if (SJ_SearchTag(&ck, "CRITAGS", "CRITAGE", &out) == NULL) {
        mwply->tag_ptr = NULL;
        mwply->tag_size = 0;
        mwply->tag_flg = 1;
        return;
    }
    if (mwply->addinf_buf != NULL) {
        memcpy(mwply->addinf_buf, out.data, out.len);
        mwply->tag_ptr = mwply->addinf_buf;
        mwply->tag_size = out.len;
        mwply->tag_flg = 1;
        SJ_GetChunk(sj, SJ_LIN_DATA, 0x7FFFFFFF, &rd);
        SJ_PutChunk(sj, SJ_LIN_FREE, &rd);
        SJ_Reset(sj);
    } else {
        mwply->tag_ptr = out.data;
        mwply->tag_size = out.len;
        mwply->tag_flg = 1;
        if (mwsftag_IsPlayM1V(mwply) != TRUE && mwply->ainf_sj != NULL) {
            SFD_SetUsrSj(mwply->sfd, 2, NULL, NULL);
        }
    }
}

/* Hands the tag record the converter needs ("SFXINFS" to "SFXINFE" in the tag block) to the
 * converter, after reading a new tag block from the additional-info stream. */
void MWSFTAG_UpdateTagInf(MWPLY mwply) {
    SJCK out;
    SJCK ck;
    SFX_OBJ *sfx;

    if (mwply->ainf_sj == NULL) {
        return;
    }
    mwsftag_GetAinfFromSj(mwply);
    sfx = mwply->sfx;
    if (mwply->tag_ptr == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    ck.data = mwply->tag_ptr;
    ck.len = mwply->tag_size;
    if (SJ_SearchTag(&ck, "SFXINFS", "SFXINFE", &out) == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    SFX_SetTagInf(sfx, out.data, out.len);
}

/* Empties the additional-info stream joint (new play). */
void MWSFTAG_ResetAinfSj(MWPLY mwply) {
    if (mwply->ainf_sj != NULL) {
        SJ_Reset(mwply->ainf_sj);
    }
}

/* No tag block seen yet. */
void MWSFTAG_InitTagInf(MWPLY mwply) {
    mwply->tag_flg = 0;
    mwply->tag_ptr = NULL;
    mwply->tag_size = 0;
    mwply->tag_no = -1;
}

/* Registers the additional-info stream joint as SFD user output channel 2; 0, or -1 when
 * SFD_SetUsrSj fails. Files of mode 2 (MPEG video only) have no such stream. */
Sint32 MWSFTAG_SetAinfSj(MWPLY mwply) {
    if (mwsftag_IsPlayM1V(mwply) == TRUE) {
        return 0;
    }
    if (mwply->ainf_sj == NULL) {
        return 0;
    }
    return (SFD_SetUsrSj(mwply->sfd, 2, mwply->ainf_sj, NULL) != 0) ? -1 : 0;
}

/* Destroys the additional-info stream joint. */
void MWSFTAG_DestroyAinfSj(MWPLY mwply) {
    if (mwply->ainf_sj != NULL) {
        SJ_Destroy(mwply->ainf_sj);
    }
}

/* Whether the creation parameters ask for the additional-info stream: component layout 0 or
 * 0x101. The original expands this test in MWSFTAG_CreateAinfSj, which comes before the public
 * MWSFTAG_IsUseAinfSj. */
static inline Bool mwsftag_IsUseAinfSj(MWSFD_CRPRM *prm) {
    if (prm->compo == 0 || prm->compo == 0x101) {
        return TRUE;
    }
    return FALSE;
}

/* Creates the additional-info stream joint over its buffer when the layout uses one (NULL
 * otherwise, and after destroying the player when the joint cannot be created). */
SJ MWSFTAG_CreateAinfSj(MWPLY mwply) {
    SJ sj;

    if (mwsftag_IsUseAinfSj(&mwply->prm) != TRUE) {
        return NULL;
    }
    sj = SJRBF_Create(mwply->ainf_buf, mwply->ainf_bsize, 0);
    if (sj == NULL) {
        MWSFSVM_Error("E201211 mwPlyCreate: can't create AddInfSJ");
        mwSfdDestroy(mwply);
        return NULL;
    }
    return sj;
}

Bool MWSFTAG_IsUseAinfSj(MWSFD_CRPRM *prm) {
    return mwsftag_IsUseAinfSj(prm);
}

/* Matching workaround: stand-ins, as above, for mwPlyFxGetOutZoffset, mwPlyFxSetOutZoffset,
 * mwPlyFxGetOutZscale and mwPlyFxSetOutZscale. */
static void mwsfsfx_StrippedFxGetOutZoffset(void) {
    MWSFSVM_Error("E2011921: mwPlyFxGetOutZoffset: handle is invalid.");
}

static void mwsfsfx_StrippedFxSetOutZoffset(void) {
    MWSFSVM_Error("E2011920: mwPlyFxSetOutZoffset: handle is invalid.");
}

static void mwsfsfx_StrippedFxGetOutZscale(void) {
    MWSFSVM_Error("E2011919: mwPlyFxGetOutZscale: handle is invalid.");
}

static void mwsfsfx_StrippedFxSetOutZscale(void) {
    MWSFSVM_Error("E2011918: mwPlyFxSetOutZscale: handle is invalid.");
}

/* Output texture size of the frame converters; the colour adjustment is reset. */
void MWSFSFX_SetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height) {
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E306091: MWSFSFX_SetOutBufSize: handle is invalid.");
        return;
    }
    sfx = mwply->sfx;
    SFX_SetOutBufSize(sfx, width, height);
    SFX_SetUnitWidth(sfx, 0);
}

/* Matching workaround: stand-in, as above, for mwPlyFxGetOutBufPitchHeight. */
static void mwsfsfx_StrippedFxGetOutBufPitchHeight(void) {
    MWSFSVM_Error("E307092: mwPlyFxGetOutBufPitchHeight: handle is invalid.");
}

/* Sets the converter's component layout. */
void MWSFSFX_SetCompoMode(MWPLY mwply, Sint32 compo) {
    SFX_SetCompoMode(mwply->sfx, compo);
}

/* Matching workaround: stand-ins, as above, for mwPlyFxSetCompoMode, mwPlyFxCnvFrmZ32 and
 * mwPlyFxCnvFrmZ16. */
static void mwsfsfx_StrippedFxSetCompoMode(void) {
    MWSFSVM_Error("E201214: mwPlyFxSetCompoMode: handle is invalid.");
    MWSFSVM_Error("E204011: mwPlyFxSetCompoMode: COMPO_Z needs setting in MWPLY Creation.");
    MWSFSVM_Error("E204012: mwPlyFxSetCompoMode: COMPO_AUTO needs setting in MWPLY Creation.");
}

static void mwsfsfx_StrippedFxCnvFrmZ32(void) {
    MWSFSVM_Error("E2011913: mwPlyFxCnvFrmZ32: handle is invalid.");
    MWSFSVM_Error("E2011914: mwPlyFxCnvFrmZ32: getfrm is failed.");
}

static void mwsfsfx_StrippedFxCnvFrmZ16(void) {
    MWSFSVM_Error("E2011911: mwPlyFxCnvFrmZ16: handle is invalid.");
    MWSFSVM_Error("E2011912: mwPlyFxCnvFrmZ16: getfrm is failed.");
}

/* Fills one plane description of the converter's source frame. (PS2 0x1A09C0) */
static inline void mwsfsfx_SetSfxBufInf(SFX_SRCPLN *pln, Uint8 *buf, Sint32 pitch, Sint32 height) {
    pln->buf = buf;
    pln->pitch = pitch;
    pln->height = height;
}

/* Component layout of the frame's header (YCC 4:2:0 planar without a valid entry). The frame's
 * gopno (its header number) selects the Sofdec header table entry. (PS2 0x1A0830) */
static inline Sint32 mwsfsfx_GetFrmFxType(MWPLY mwply, MWS_FRM *frm) {
    Sint32 idx = frm->concat_cnt % MWSFFRM_SFHINF_NUM;
    Sint32 fxtype;

    if (mwply->sfhinf[idx].valid != 1) {
        fxtype = SFX_COMPO_OPAQ;
    } else {
        fxtype = mwply->sfhinf[idx].fxtype;
    }
    return fxtype;
}

/* Whether the frame's header asks for colour-space conversion. The function of the PlayStation 2
 * release returns the header's value and leaves the comparison to its caller. (PS2 0x1A07E0) */
static inline Bool mwsfsfx_IsFrmHdrCcs(MWPLY mwply, MWS_FRM *frm) {
    Sint32 idx = frm->concat_cnt % MWSFFRM_SFHINF_NUM;
    Sint32 ccs;

    if (mwply->sfhinf[idx].valid != 1) {
        ccs = 0;
    } else {
        ccs = mwply->sfhinf[idx].ccs;
    }
    return ccs == 1;
}

/* The four messages use the names and declaration order in the RE4 GameCube converter.
 * The original pool has them in reverse order of use. Inline literals change five offsets. */
static const Char8 mwsfsfx_msg_chromapos[] = "E301274 : chromapos is invalid.";
static const Char8 mwsfsfx_msg_chroma_format[] = "E301273 : chroma_format is invalid.";
static const Char8 mwsfsfx_msg_pic_struct[] = "E301272 : picture_structure is invalid.";
static const Char8 mwsfsfx_msg_buffmt[] = "E201184 : MwsfdBufFmt value is invalid.";

/* Describe the Y, Cb and Cr planes of a planar 4:2:0 frame. Each chroma plane has half
 * the luma height and its own line stride. Helper name and boundary inferred: in the
 * PlayStation 2 release this is a part of mwsfsfx_SetYcc420plnInfToSfx (0x1A08E0), which
 * also sets the frame's size and describes the frames of the other formats. */
static inline void mwsfsfx_SetYccPlanes(SFX_SRCPLN *planes, void *pixels, Sint32 width,
                                        Sint32 height) {
    MWSFD_YCCPLN ycc;
    Sint32 chromaHeight;
    /* Matching workaround: use one buffer pointer for the three planes. Passing the fields
     * directly loads the Cb pitch before its address, reversing two words. Revisit when the
     * original plane setup is known. */
    Uint8 *buffer;

    mwPlyCalcYccPlane(pixels, width, height, &ycc);
    buffer = ycc.y;
    mwsfsfx_SetSfxBufInf(&planes[0], buffer, ycc.ywidth, height);

    chromaHeight = height / 2;
    buffer = ycc.cb;
    mwsfsfx_SetSfxBufInf(&planes[1], buffer, ycc.cbwidth, chromaHeight);
    buffer = ycc.cr;
    mwsfsfx_SetSfxBufInf(&planes[2], buffer, ycc.crwidth, chromaHeight);
}

/* Translates a player frame into the converter's source frame (planes, size, picture structure,
 * chroma format and positions, tag information and colour conversion flag) and, unless the
 * creation fixed it, takes the player's component layout from the frame's header; then programs
 * the converter with the player's component layout. */
void MWSFSFX_CnvFrmInfToSfx(MWPLY mwply, MWS_FRM *frm, SFX_SRCFRM *src) {
    Sint32 tag_len;
    Uint8 *tag_ptr;
    Sint32 val;
    Sint32 width;
    Sint32 height;
    Bool ccs;
    Sint32 compo;

    switch (frm->fmt) {
    case 1:
        val = 1;
        break;
    case 2:
        val = 2;
        break;
    case 3:
        val = 3;
        break;
    default:
        MWSFSVM_Error(mwsfsfx_msg_buffmt);
        val = 3;
        break;
    }
    src->frmfmt = val;
    width = frm->width;
    height = frm->height;
    src->width = width;
    src->height = height;
    if (frm->fmt != 3) {
        mwsfsfx_SetSfxBufInf(&src->pln[0], frm->bufadr, width, height);
    } else {
        mwsfsfx_SetYccPlanes(src->pln, frm->bufadr, width, height);
    }
    src->frmno = frm->fno_per_file;
    SFX_GetTagInf(mwply->sfx, &tag_ptr, &tag_len);
    src->tag_ptr = tag_ptr;
    src->tag_len = tag_len;
    src->field_0x58 = 0;
    src->field_0x5C = 0;
    val = 3;
    switch (mwply->picture_structure) {
    case MPV_PSTRUCT_TOP:
        val = 1;
        break;
    case MPV_PSTRUCT_BOTTOM:
        val = 2;
        break;
    case MPV_PSTRUCT_FRAME:
        val = 3;
        break;
    default:
        MWSFSVM_Error(mwsfsfx_msg_pic_struct);
        break;
    }
    src->frmdetail.picture_structure = val;
    val = 1;
    switch (mwply->chroma_format) {
    case 1:
        val = 1;
        break;
    case 2:
        val = 2;
        break;
    case 3:
        val = 3;
        break;
    default:
        MWSFSVM_Error(mwsfsfx_msg_chroma_format);
        break;
    }
    src->frmdetail.chroma_format = val;
    src->frmdetail.progressive_frame = mwply->progressive_frame;
    src->frmdetail.top_field_first = mwply->top_field_first;
    src->frmdetail.repeat_first_field = mwply->repeat_first_field;
    val = 1;
    switch (mwply->chromapos_h) {
    case 0:
        val = 0;
        break;
    case 1:
        val = 1;
        break;
    default:
        MWSFSVM_Error(mwsfsfx_msg_chromapos);
        break;
    }
    src->frmdetail.chromapos_h = val;
    val = 1;
    switch (mwply->chromapos_v) {
    case 0:
        val = 0;
        break;
    case 1:
        val = 1;
        break;
    default:
        MWSFSVM_Error(mwsfsfx_msg_chromapos);
        break;
    }
    src->frmdetail.chromapos_v = val;
    src->usrdat = frm->sudat;
    src->usrsiz = frm->sud_size;
    ccs = mwsfsfx_IsFrmHdrCcs(mwply, frm);
    if (frm->sudat != NULL) {
        if (SUD_AnalyTypeCcs(frm->sudat, frm->sud_size) == 1) {
            ccs = TRUE;
        } else {
            ccs = FALSE;
        }
    }
    src->coladj = ccs;
    src->fxtype = mwsfsfx_GetFrmFxType(mwply, frm);
    if (mwply->compo_fix == 0) {
        compo = mwsfsfx_GetFrmFxType(mwply, frm);
        if (compo != -1) {
            mwply->compo = compo;
        } else {
            mwply->compo = SFX_COMPO_OPAQ;
        }
    }
    SFX_SetCompoMode(mwply->sfx, mwply->compo);
}

/* Destroys the converter handle. */
void MWSFSFX_Destroy(SFX_OBJ *sfx) {
    SFX_Destroy(sfx);
}

/* Creates a converter handle in the given work area. The picture size arguments are unused. */
SFX_OBJ *MWSFSFX_Create(void *work, Sint32 wsize, Sint32 width, Sint32 height) {
    return SFX_Create(work, wsize);
}

/* Returns the work size of the frame converter handle; it does not depend on the picture size
 * (width and height are the caller's arguments and unused). */
Sint32 MWSFSFX_CalcHnWorkSiz(Sint32 width, Sint32 height) {
    return 0x301F;
}

/* Stops the converter library. */
void MWSFSFX_Finish(void) {
    SFX_Finish();
}

/* Error callback installed by MWSFSFX_Init: passes the converter's message to the player's error
 * handler. The object argument is unused. */
void mwsfsfx_SfxErrCbFn(void *obj, const Char8 *msg) {
    MWSFSVM_Error(msg);
}

/* Starts the converter library and routes its errors to the player. */
void MWSFSFX_Init(void) {
    SFX_Init();
    SFX_SetErrFn(mwsfsfx_SfxErrCbFn, NULL);
}
