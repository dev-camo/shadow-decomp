/* CRI Sofdec MW player (mwsfdsfx.c): gives frames to the converter (SFX), sets the converter of a
 * player, and has the stream with additional information (tags).
 *
 * The names of MWSFD_IsColAdjFrame, MWSFD_IsColAdjFile and MWSFD_GetFxType are known from Xenoblade
 * Chronicles, where these three stand in the same order and have the same sizes, and that of
 * MWSFSFX_DecideCompoMode from Mortal Kombat: Deception. Inferred are the names of
 * MWSFSFX_CnvFrmByCbFunc and MWSFSFX_CnvFrmClipByCbFunc. */
#include <stddef.h>
#include <string.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/sud.h"

static void mwsfsfx_SfxErrCbFn(void *obj, const Char8 *msg);
static void mwsfsfx_CnvFrmInfToSfx(MWPLY_OBJ *mwply, MwsfdFrmObj *frm, SFX_SRCFRM *src);
static Sint32 mwsfsfx_CnvFrmFmtTypeToSfx(MwsfdBufFmt buffmt);
static void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmObj *frm, SFX_SRCFRM *src);
static void mwsfsfx_SetNfrm(MwsfdFrmObj *frm, SFX_SRCFRM *src);
static void mwsfsfx_SetSfxBufInf(SFX_SRCPLN *pln, Uint8 *buf, Sint32 pitch, Sint32 height);
static void mwsfsfx_SetSfxInfTag(MWPLY_OBJ *mwply, MwsfdFrmObj *frm, SFX_SRCFRM *src);
static void mwsfsfx_SetFrmDetail(MWPLY_OBJ *mwply, SFX_SRCFRM *src);
static Sint32 mwsfsfx_CnvPictureStructure(MWPLY_OBJ *mwply);
static Sint32 mwsfsfx_CnvSfxChromaFormat(MWPLY_OBJ *mwply);
static Sint32 mwsfsfx_CnvSfxChromaPos(Sint32 chromapos);
static void MWSFSFX_SetOutBufSize(MWPLY_OBJ *mwply, Sint32 width, Sint32 height, Sint32 unit_width);
static Bool mwsftag_IsPlayM1V(MWPLY_OBJ *mwply);
static void mwsftag_GetAinfFromSj(MWPLY_OBJ *mwply);
static void mwsftag_GetSFXinfFromAinf(MWPLY_OBJ *mwply);

/* Starts the converter library and routes its errors to the player. */
void MWSFSFX_Init(void) {
    SFX_Init();
    SFX_SetErrFn(mwsfsfx_SfxErrCbFn, NULL);
}

static void mwsfsfx_SfxErrCbFn(void *obj, const Char8 *msg) {
    MWSFSVM_Error(msg);
}

void MWSFSFX_Finish(void) {
    SFX_Finish();
}

/* Work size of a converter handle. It does not depend on the picture size. */
Sint32 MWSFSFX_CalcHnWorkSiz(Sint32 width, Sint32 height) {
    return SFX_MIN_WORK_SIZE;
}

SFX_OBJ *MWSFSFX_Create(void *work, Sint32 wsize, Sint32 width, Sint32 height) {
    return SFX_Create(work, wsize);
}

void MWSFSFX_Destroy(SFX_OBJ *sfx) {
    SFX_Destroy(sfx);
}

SFX_OBJ *MWSFSFX_GetSfxHn(MWPLY_OBJ *mwply) {
    return mwply->sfx;
}

/* Describes the player frame as the converter's source frame and gives the converter the frame's
 * composition mode. */
static void mwsfsfx_CnvFrmInfToSfx(MWPLY_OBJ *mwply, MwsfdFrmObj *frm, SFX_SRCFRM *src) {
    src->frmfmt = mwsfsfx_CnvFrmFmtTypeToSfx(frm->buffmt);
    mwsfsfx_SetYcc420plnInfToSfx(frm, src);
    mwsfsfx_SetNfrm(frm, src);
    mwsfsfx_SetSfxInfTag(mwply, frm, src);
    mwsfsfx_SetFrmDetail(mwply, src);
    src->usrdat = frm->sud_ptr;
    src->usrsiz = frm->sud_size;
    src->coladj = MWSFD_IsColAdjFrame(mwply, frm);
    src->fxtype = MWSFD_GetFxType(mwply, frm->concat_cnt);
    MWSFSFX_DecideCompoMode(mwply, frm);
}

/* Sets the converter's composition mode: the one given at creation, otherwise the one of the
 * frame's Sofdec header. (PS2 0x1A0728) */
void MWSFSFX_DecideCompoMode(MWPLY_OBJ *mwply, MwsfdFrmObj *frm) {
    Sint32 fxtype;

    if (mwply->compo_fix == MWSFD_COMPO_AUTO) {
        fxtype = MWSFD_GetFxType(mwply, frm->concat_cnt);
        if (fxtype != -1) {
            mwply->compo = fxtype;
        } else {
            mwply->compo = SFX_COMPO_OPAQ;
        }
    }
    SFX_SetCompoMode(MWSFSFX_GetSfxHn(mwply), mwply->compo);
}

/* Whether the converter has to adjust the colours of the frame. What the picture's user data says
 * goes before what the Sofdec header says. (PS2 0x1A0790) */
Bool MWSFD_IsColAdjFrame(MWPLY_OBJ *mwply, MwsfdFrmObj *frm) {
    Bool coladj;

    coladj = MWSFD_IsColAdjFile(mwply, frm->concat_cnt) == TRUE;
    if (frm->sud_ptr != NULL) {
        if (SUD_AnalyTypeCcs(frm->sud_ptr, frm->sud_size) == TRUE) {
            coladj = TRUE;
        } else {
            coladj = FALSE;
        }
    }
    return coladj;
}

/* Whether Sofdec header number sfhno asks for it; FALSE when the header is not in the table.
 * (PS2 0x1A07E0) */
Bool MWSFD_IsColAdjFile(MWPLY_OBJ *mwply, Sint32 sfhno) {
    Sint32 no = sfhno % MWSFFRM_SFHINF_NUM;

    if (mwply->sfhinf[no].valid != 1) {
        return FALSE;
    }
    return mwply->sfhinf[no].coladj;
}

/* The composition mode that Sofdec header number sfhno gave; opaque when the header is not in the
 * table. (PS2 0x1A0830) */
Sint32 MWSFD_GetFxType(MWPLY_OBJ *mwply, Sint32 sfhno) {
    Sint32 no = sfhno % MWSFFRM_SFHINF_NUM;

    if (mwply->sfhinf[no].valid != 1) {
        return SFX_COMPO_OPAQ;
    }
    return mwply->sfhinf[no].fxtype;
}

static Sint32 mwsfsfx_CnvFrmFmtTypeToSfx(MwsfdBufFmt buffmt) {
    Sint32 frmfmt;

    switch (buffmt) {
    case MWSFD_BUFFMT_MB_YCC420:
        frmfmt = SFX_FRMFMT_MB_YCC420;
        break;
    case MWSFD_BUFFMT_MB_ARGB8888:
        frmfmt = SFX_FRMFMT_MB_ARGB8888;
        break;
    case MWSFD_BUFFMT_PLN_YCC420:
        frmfmt = SFX_FRMFMT_PLN_YCC420;
        break;
    default:
        MWSFSVM_Error("E201184 : MwsfdBufFmt value is invalid.");
        frmfmt = SFX_FRMFMT_PLN_YCC420;
        break;
    }
    return frmfmt;
}

/* Sets the picture size and the planes. The planar format has a plane each for Y, Cb and Cr, the
 * chroma ones with half the lines; the other formats are one plane. */
static void mwsfsfx_SetYcc420plnInfToSfx(MwsfdFrmObj *frm, SFX_SRCFRM *src) {
    MwsfdYccPlane ycc;
    Sint32 width;
    Sint32 height;
    Sint32 cheight;
    /* Matching workaround: one pointer for the three planes. With the members passed directly the
     * compiler loads the pitch of the Cb plane before its address; the original loads the address
     * first. Revisit when the original's statements are known. */
    Uint8 *buf;

    width = frm->width;
    height = frm->height;
    src->width = width;
    src->height = height;
    if (frm->buffmt != MWSFD_BUFFMT_PLN_YCC420) {
        mwsfsfx_SetSfxBufInf(&src->pln[0], frm->bufadr, width, height);
    } else {
        mwPlyCalcYccPlane(frm->bufadr, width, height, &ycc);
        buf = ycc.y_ptr;
        mwsfsfx_SetSfxBufInf(&src->pln[0], buf, ycc.y_width, height);

        cheight = height / 2;
        buf = ycc.cb_ptr;
        mwsfsfx_SetSfxBufInf(&src->pln[1], buf, ycc.cb_width, cheight);
        buf = ycc.cr_ptr;
        mwsfsfx_SetSfxBufInf(&src->pln[2], buf, ycc.cr_width, cheight);
    }
}

static void mwsfsfx_SetNfrm(MwsfdFrmObj *frm, SFX_SRCFRM *src) {
    src->frmno = frm->fno_per_file;
}

static void mwsfsfx_SetSfxBufInf(SFX_SRCPLN *pln, Uint8 *buf, Sint32 pitch, Sint32 height) {
    pln->buf = buf;
    pln->pitch = pitch;
    pln->height = height;
}

static void mwsfsfx_SetSfxInfTag(MWPLY_OBJ *mwply, MwsfdFrmObj *frm, SFX_SRCFRM *src) {
    Sint8 *tag_ptr;
    Sint32 tag_len;

    SFX_GetTagInf(mwply->sfx, &tag_ptr, &tag_len);
    src->tag_ptr = tag_ptr;
    src->tag_len = tag_len;
    src->field_0x58 = 0;
    src->field_0x5C = 0;
}

static void mwsfsfx_SetFrmDetail(MWPLY_OBJ *mwply, SFX_SRCFRM *src) {
    MWSFD_FRMDETAIL *detail = &mwply->frmdetail;
    SFX_FRMDETAIL *sfxdetail = &src->frmdetail;

    sfxdetail->picture_structure = mwsfsfx_CnvPictureStructure(mwply);
    sfxdetail->chroma_format = mwsfsfx_CnvSfxChromaFormat(mwply);
    sfxdetail->progressive_frame = detail->progressive_frame;
    sfxdetail->top_field_first = detail->top_field_first;
    sfxdetail->repeat_first_field = detail->repeat_first_field;
    sfxdetail->chromapos_h = mwsfsfx_CnvSfxChromaPos(detail->chromapos_h);
    sfxdetail->chromapos_v = mwsfsfx_CnvSfxChromaPos(detail->chromapos_v);
}

static Sint32 mwsfsfx_CnvPictureStructure(MWPLY_OBJ *mwply) {
    Sint32 picture_structure = 3;

    switch (mwply->frmdetail.picture_structure) {
    case MPV_PSTRUCT_TOP:
        picture_structure = 1;
        break;
    case MPV_PSTRUCT_BOTTOM:
        picture_structure = 2;
        break;
    case MPV_PSTRUCT_FRAME:
        picture_structure = 3;
        break;
    default:
        MWSFSVM_Error("E301272 : picture_structure is invalid.");
        break;
    }
    return picture_structure;
}

static Sint32 mwsfsfx_CnvSfxChromaFormat(MWPLY_OBJ *mwply) {
    Sint32 chroma_format = 1;

    switch (mwply->frmdetail.chroma_format) {
    case 1:
        chroma_format = 1;
        break;
    case 2:
        chroma_format = 2;
        break;
    case 3:
        chroma_format = 3;
        break;
    default:
        MWSFSVM_Error("E301273 : chroma_format is invalid.");
        break;
    }
    return chroma_format;
}

static Sint32 mwsfsfx_CnvSfxChromaPos(Sint32 chromapos) {
    Sint32 sfxpos = 1;

    switch (chromapos) {
    case 0:
        sfxpos = 0;
        break;
    case 1:
        sfxpos = 1;
        break;
    default:
        MWSFSVM_Error("E301274 : chromapos is invalid.");
        break;
    }
    return sfxpos;
}

/* Converts the frame into a 16-bit Z buffer. (PS2 0x1A0BF0) */
void mwPlyFxCnvFrmZ16(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *zout) {
    MWPLY_OBJ *obj = mwply;
    SFX_SRCFRM src;
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011911: mwPlyFxCnvFrmZ16: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E2011912: mwPlyFxCnvFrmZ16: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(obj);
    mwsfsfx_CnvFrmInfToSfx(obj, frm, &src);
    SFX_CnvFrmZ16(sfx, &src, zout);
}

/* Converts the frame into a 32-bit Z buffer. (PS2 0x1A0CA0) */
void mwPlyFxCnvFrmZ32(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *zout) {
    MWPLY_OBJ *obj = mwply;
    SFX_SRCFRM src;
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011913: mwPlyFxCnvFrmZ32: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E2011914: mwPlyFxCnvFrmZ32: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(obj);
    mwsfsfx_CnvFrmInfToSfx(obj, frm, &src);
    SFX_CnvFrmZ32(sfx, &src, zout);
}

/* Sets the composition mode. Those that need the additional-info stream (MWSFD_COMPO_AUTO, which
 * takes the mode from the stream, and MWSFD_COMPO_Z) must have been asked for at creation.
 * (PS2 0x1A0D50) */
void mwPlyFxSetCompoMode(MWPLY mwply, Sint32 mode) {
    MWPLY_OBJ *obj = mwply;
    Sint32 compo = mode;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E201214: mwPlyFxSetCompoMode: handle is invalid.");
        return;
    }
    if (obj->ainf_sj == NULL) {
        if (mode == MWSFD_COMPO_Z) {
            MWSFSVM_Error("E204011: mwPlyFxSetCompoMode: COMPO_Z needs setting in MWPLY Creation.");
            return;
        }
        if (mode == MWSFD_COMPO_AUTO) {
            MWSFSVM_Error(
                "E204012: mwPlyFxSetCompoMode: COMPO_AUTO needs setting in MWPLY Creation.");
            return;
        }
    }
    if (mwPlyGetStat(mwply) == MWSFD_STAT_PLAYING && mode == MWSFD_COMPO_AUTO) {
        compo = mwPlyGetFxType(mwply);
        if (compo == -1) {
            compo = SFX_COMPO_OPAQ;
        }
    }
    MWSFSFX_SetCompoMode(obj, compo);
}

void MWSFSFX_SetCompoMode(MWPLY_OBJ *mwply, Sint32 compo) {
    SFX_SetCompoMode(MWSFSFX_GetSfxHn(mwply), compo);
}

/* The composition mode. The two kinds of three alpha values are both given as MWSFD_COMPO_ALPH3.
 * (PS2 0x1A0E80) */
Sint32 mwPlyFxGetCompoMode(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 compo;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011915: mwPlyFxGetCompoMode: handle is invalid.");
        return 0;
    }
    compo = SFX_GetCompoMode(MWSFSFX_GetSfxHn(obj));
    if (compo == SFX_COMPO_ALPH3110 || compo == SFX_COMPO_ALPH3211) {
        compo = MWSFD_COMPO_ALPH3;
    }
    return compo;
}

/* Size of the output buffer: the bytes of a line and the lines. (PS2 0x1A0EF8) */
void mwPlyFxSetOutBufPitchHeight(MWPLY mwply, Sint32 pitch, Sint32 height) {
    MWPLY_OBJ *obj = mwply;

    MWSFSFX_SetOutBufSize(obj, pitch, height, 0);
}

/* (PS2 0x1A0F10) */
void mwPlyFxGetOutBufPitchHeight(MWPLY mwply, Sint32 *pitch, Sint32 *height) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E307092: mwPlyFxGetOutBufPitchHeight: handle is invalid.");
        return;
    }
    SFX_GetOutBufSize(MWSFSFX_GetSfxHn(obj), pitch, height);
}

void mwPlyFxSetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height) {
    MWPLY_OBJ *obj = mwply;

    MWSFSFX_SetOutBufSize(obj, width, height, 0);
}

/* (PS2 0x1A0FA8) */
void mwPlyFxGetOutBufSize(MWPLY mwply, Sint32 *width, Sint32 *height) {
    mwPlyFxGetOutBufPitchHeight(mwply, width, height);
}

static void MWSFSFX_SetOutBufSize(MWPLY_OBJ *mwply, Sint32 width, Sint32 height,
                                  Sint32 unit_width) {
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E306091: MWSFSFX_SetOutBufSize: handle is invalid.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    SFX_SetOutBufSize(sfx, width, height);
    SFX_SetUnitWidth(sfx, unit_width);
}

/* (PS2 0x1A1060) */
void mwPlyFxSetOutZscale(MWPLY mwply, Sint32 zscale) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011918: mwPlyFxSetOutZscale: handle is invalid.");
        return;
    }
    SFX_SetOutZscale(MWSFSFX_GetSfxHn(obj), zscale);
}

/* (PS2 0x1A10D0) */
Sint32 mwPlyFxGetOutZscale(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011919: mwPlyFxGetOutZscale: handle is invalid.");
        return 0;
    }
    return SFX_GetOutZscale(MWSFSFX_GetSfxHn(obj));
}

/* (PS2 0x1A1130) */
void mwPlyFxSetOutZoffset(MWPLY mwply, Sint32 zoffset) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011920: mwPlyFxSetOutZoffset: handle is invalid.");
        return;
    }
    SFX_SetOutZoffset(MWSFSFX_GetSfxHn(obj), zoffset);
}

/* (PS2 0x1A11A0) */
Sint32 mwPlyFxGetOutZoffset(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011921: mwPlyFxGetOutZoffset: handle is invalid.");
        return 0;
    }
    return SFX_GetOutZoffset(MWSFSFX_GetSfxHn(obj));
}

/* Files with only MPEG video have no additional-info stream. */
static Bool mwsftag_IsPlayM1V(MWPLY_OBJ *mwply) {
    return mwply->prm.ftype == MWSFD_FTYPE_MPV;
}

/* Whether the creation parameters ask for the additional-info stream. */
Bool MWSFTAG_IsUseAinfSj(MwsfdCrePrm *prm) {
    if (prm->compo_mode == MWSFD_COMPO_AUTO || prm->compo_mode == MWSFD_COMPO_Z) {
        return TRUE;
    }
    return FALSE;
}

/* Creates the additional-info stream joint, or returns NULL when none is used. When it cannot be
 * created the player is destroyed. */
SJ MWSFTAG_CreateAinfSj(MWPLY_OBJ *mwply) {
    SJ sj;

    if (MWSFTAG_IsUseAinfSj(&mwply->prm) != TRUE) {
        return NULL;
    }
    sj = SJRBF_Create(mwply->ainf_buf, mwply->ainf_bsize, 0);
    if (sj == NULL) {
        MWSFSVM_Error("E201211 mwPlyCreate: can't create AddInfSJ");
        mwPlyDestroy(mwply);
        return NULL;
    }
    return sj;
}

void MWSFTAG_DestroyAinfSj(MWPLY_OBJ *mwply) {
    if (mwply->ainf_sj != NULL) {
        SJ_Destroy(mwply->ainf_sj);
    }
}

/* Makes the decoder write user stream 2 into the additional-info stream joint. Returns 0, or -1
 * when the decoder refuses it. */
Sint32 MWSFTAG_SetAinfSj(MWPLY_OBJ *mwply) {
    if (mwsftag_IsPlayM1V(mwply) == TRUE) {
        return 0;
    }
    if (mwply->ainf_sj == NULL) {
        return 0;
    }
    return (SFD_SetUsrSj(mwply->sfd, 2, mwply->ainf_sj, NULL) != 0) ? -1 : 0;
}

void MWSFTAG_InitTagInf(MWPLY_OBJ *mwply) {
    MWSFD_TAGINF *taginf = &mwply->taginf;

    taginf->set = 0;
    taginf->ptr = NULL;
    taginf->len = 0;
    mwply->tag_no = -1;
}

void MWSFTAG_ResetAinfSj(MWPLY_OBJ *mwply) {
    if (mwply->ainf_sj != NULL) {
        SJ_Reset(mwply->ainf_sj);
    }
}

/* Reads a new tag block from the additional-info stream and gives the converter its part of it. */
void MWSFTAG_UpdateTagInf(MWPLY_OBJ *mwply) {
    if (mwply->ainf_sj == NULL) {
        return;
    }
    mwsftag_GetAinfFromSj(mwply);
    mwsftag_GetSFXinfFromAinf(mwply);
}

/* Finds the tag block ("CRITAGS" to "CRITAGE") in the additional-info stream joint. With a buffer
 * of the user it is copied there and the joint is emptied for the next one; otherwise it stays in
 * the joint, which the decoder then stops filling. */
static void mwsftag_GetAinfFromSj(MWPLY_OBJ *mwply) {
    MWSFD_TAGINF *taginf = &mwply->taginf;
    MWSFD_ADDINF *addinf;
    SJ sj = mwply->ainf_sj;
    SJCK ck;
    SJCK out;
    SJCK rd;
    Sint32 ndata;
    Sint8 *tag;

    ndata = SJ_GetNumData(sj, SJ_LIN_DATA);
    if (ndata == 0) {
        taginf->ptr = NULL;
        taginf->len = 0;
        taginf->set = 1;
        return;
    }
    ck.data = mwply->ainf_buf;
    ck.len = ndata;
    tag = SJ_SearchTag(&ck, "CRITAGS", "CRITAGE", &out);
    if (tag == NULL) {
        taginf->ptr = NULL;
        taginf->len = 0;
        taginf->set = 1;
        return;
    }
    addinf = &mwply->addinf;
    if (addinf->buf != NULL) {
        memcpy(addinf->buf, out.data, out.len);
        taginf->ptr = addinf->buf;
        taginf->len = out.len;
        taginf->set = 1;
        SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &rd);
        SJ_PutChunk(sj, SJ_LIN_FREE, &rd);
        SJ_Reset(sj);
    } else {
        taginf->ptr = out.data;
        taginf->len = out.len;
        taginf->set = 1;
        MWSFTAG_ClearUsrSj(mwply);
    }
}

/* Gives the player a buffer for the tag block. (PS2 0x1A1568) */
void mwPlyAttachAddInfBuf(MWPLY mwply, void *buf, Sint32 bsize) {
    MWPLY_OBJ *obj = mwply;
    MWSFD_ADDINF *addinf = &obj->addinf;

    if (bsize < MWSFD_ADDINF_BSIZE) {
        MWSFSVM_Error("W2121001 : mwPlyAttachAddInfBuf(): bufsize is short.");
    }
    addinf->buf = buf;
    addinf->bsize = bsize;
}

/* Gives the converter the "SFXINFS" to "SFXINFE" record of the tag block. */
static void mwsftag_GetSFXinfFromAinf(MWPLY_OBJ *mwply) {
    MWSFD_TAGINF *taginf = &mwply->taginf;
    SFX_OBJ *sfx = mwply->sfx;
    SJCK ck;
    SJCK out;

    if (taginf->ptr == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    ck.data = taginf->ptr;
    ck.len = taginf->len;
    if (SJ_SearchTag(&ck, "SFXINFS", "SFXINFE", &out) == NULL) {
        SFX_SetTagInf(sfx, NULL, 0);
        return;
    }
    SFX_SetTagInf(sfx, out.data, out.len);
}

/* Stops the decoder from writing user stream 2. Returns 0, or -1 when the decoder refuses it. */
Sint32 MWSFTAG_ClearUsrSj(MWPLY_OBJ *mwply) {
    if (mwsftag_IsPlayM1V(mwply) == TRUE) {
        return 0;
    }
    if (mwply->ainf_sj == NULL) {
        return 0;
    }
    return (SFD_SetUsrSj(mwply->sfd, 2, NULL, NULL) != 0) ? -1 : 0;
}

/* Makes the 16-bit Z table for the frame. (PS2 0x1A1940) */
void MWSFD_MakeTblZ16(MWPLY_OBJ *mwply, MwsfdFrmObj *frm) {
    SFX_SRCFRM src;
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E202283: MWSFD_MakeTblZ16: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E202284: MWSFD_MakeTblZ16: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &src);
    SFX_MakeTblZ16(sfx, &src);
}

/* Makes the 32-bit Z table for the frame. (PS2 0x1A19E0) */
void MWSFD_MakeTblZ32(MWPLY_OBJ *mwply, MwsfdFrmObj *frm) {
    SFX_SRCFRM src;
    SFX_OBJ *sfx;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E202285: MWSFD_MakeTblZ32: handle is invalid.");
        return;
    }
    if (frm->bufadr == NULL) {
        MWSFSVM_Error("E202286: MWSFD_MakeTblZ32: getfrm is failed.");
        return;
    }
    sfx = MWSFSFX_GetSfxHn(mwply);
    mwsfsfx_CnvFrmInfToSfx(mwply, frm, &src);
    SFX_MakeTblZ32(sfx, &src);
}

/* Whether the converter writes the lines from the bottom to the top. (PS2 0x1A1C10) */
void mwPlySetCnvBottomUp(MWPLY mwply, Bool sw) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E404010: mwPlySetCnvBottomUp: handle is invalid.");
        return;
    }
    SFX_SetCnvBottomUp(MWSFSFX_GetSfxHn(obj), sw);
}

/* (PS2 0x1A1C80) */
Bool mwPlyGetCnvBottomUp(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E404011: mwPlyGetCnvBottomUp: handle is invalid.");
        return 0;
    }
    return SFX_GetCnvBottomUp(MWSFSFX_GetSfxHn(obj));
}

/* Converts the frame into buf with cnvfn. (PS2 0x1A1CF8) */
void MWSFSFX_CnvFrmByCbFunc(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *buf, SFX_CNVFN cnvfn) {
    MWSFSFX_CnvFrmClipByCbFunc(mwply, frm, buf, cnvfn, 0, 0, frm->width, frm->height);
}

/* Converts the part (x, y, width, height) of the frame into buf with cnvfn. (PS2 0x1A1D20) */
void MWSFSFX_CnvFrmClipByCbFunc(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *buf, SFX_CNVFN cnvfn,
                                Sint32 x, Sint32 y, Sint32 width, Sint32 height) {
    MWPLY_OBJ *obj = mwply;
    SFX_SRCFRM src;
    SFX_FRM dst;
    SFX_OBJ *sfx;

    sfx = obj->sfx;
    mwsfsfx_CnvFrmInfToSfx(obj, frm, &src);
    SFX_MakeCftDstBuf(sfx, &src, buf, &dst, x, y, width, height);
    SFX_SetCnvFrmCbFunc(sfx, cnvfn);
    SFX_CnvFrmByCbFunc(sfx, &src, &dst);
}

/* Gives the converter the work area that the conversion of frames needs. The name is that of the
 * function with these parameters in CRI's header for a later version. (PS2 0x1A1E98) */
void mwPlySetCnvFrmWorkBuffer(MWPLY mwply, Uint8 *workbuf, Sint32 worksize) {
    MWPLY_OBJ *obj = mwply;

    SFX_SetCnvFrmWork(obj->sfx, obj->prm.max_width, obj->prm.max_height, mwPlyFxGetCompoMode(mwply),
                      workbuf, worksize);
}
