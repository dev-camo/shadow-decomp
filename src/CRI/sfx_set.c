/* CRI SFX (sfx_set.c): the settings of a handle (composition, size of the output, tags, scale and
 * offset of Z values, division in fields), and the functions that cut a frame.
 *
 * The linker dropped the functions that only the unused part of mwsfdsfx.c calls: SFX_GetCompoMode,
 * SFX_GetOutBufSize, the four Z functions and SFX_SetCnvBottomUp.
 *
 * The name of SFX_GetCnvBottomUp is known from Xenoblade Chronicles, that of SFX_SetCnvBottomUp is
 * inferred from it. */
#include <stddef.h>

#include "CRI/sfx.h"
#include "CRI/sj.h"

static void sfxset_ShiftBufInfByPix(SFX_SRCPLN *pln, Sint32 y, Sint32 x);

void SFX_SetCompoMode(SFX_OBJ *sfx, Sint32 compo) {
    sfx->compo = compo;
}

/* (PS2 0x1BDBE0) */
Sint32 SFX_GetCompoMode(SFX_OBJ *sfx) {
    return sfx->compo;
}

/* The size of the output buffer; 0 stands for the size of the frame. */
void SFX_SetOutBufSize(SFX_OBJ *sfx, Sint32 width, Sint32 height) {
    sfx->outbuf_width = width;
    sfx->outbuf_height = height;
}

/* (PS2 0x1BDBF8) */
void SFX_GetOutBufSize(SFX_OBJ *sfx, Sint32 *width, Sint32 *height) {
    *width = sfx->outbuf_width;
    *height = sfx->outbuf_height;
}

void SFX_SetUnitWidth(SFX_OBJ *sfx, Sint32 unit_width) {
    sfx->unit_width = unit_width;
}

/* Stores the tag information and passes its "SFXZ" part to the Z object. */
void SFX_SetTagInf(SFX_OBJ *sfx, Sint8 *tag_ptr, Sint32 tag_len) {
    SJCK inf;
    SJCK out;
    SFXZ_OBJ *sfxz;

    sfxz = sfx->sfxz;
    sfx->taginf.ptr = tag_ptr;
    sfx->taginf.len = tag_len;
    inf.data = tag_ptr;
    inf.len = tag_len;
    if (SJ_SearchTag(&inf, "SFXZ", "SFXINFE", &out) == NULL) {
        SFXZ_SetTagInf(sfxz, NULL, 0);
    } else {
        SFXZ_SetTagInf(sfxz, out.data, out.len);
    }
    sfx->taginf.set = 1;
}

/* The tag information given to SFX_SetTagInf, or NULL and 0 when there is none. */
void SFX_GetTagInf(SFX_OBJ *sfx, Sint8 **tag_ptr, Sint32 *tag_len) {
    if (sfx->taginf.set != 1) {
        *tag_ptr = NULL;
        *tag_len = 0;
    } else {
        *tag_ptr = sfx->taginf.ptr;
        *tag_len = sfx->taginf.len;
    }
}

/* (PS2 0x1BDD50) */
void SFX_SetOutZscale(SFX_OBJ *sfx, Sint32 zscale) {
    sfx->zscale = zscale;
}

/* (PS2 0x1BDD58) */
Sint32 SFX_GetOutZscale(SFX_OBJ *sfx) {
    return sfx->zscale;
}

/* (PS2 0x1BDD60) */
void SFX_SetOutZoffset(SFX_OBJ *sfx, Sint32 zoffset) {
    sfx->zoffset = zoffset;
}

/* (PS2 0x1BDD68) */
Sint32 SFX_GetOutZoffset(SFX_OBJ *sfx) {
    return sfx->zoffset;
}

Sint32 SFX_GetSplitField(SFX_OBJ *sfx) {
    return sfx->split_field;
}

Sint32 SFX_GetProgOut(SFX_OBJ *sfx) {
    return sfx->prog_out;
}

/* (PS2 0x1BDE68) */
void SFX_SetCnvBottomUp(SFX_OBJ *sfx, Sint32 bottom_up) {
    sfx->bottom_up = bottom_up;
}

Sint32 SFX_GetCnvBottomUp(SFX_OBJ *sfx) {
    return sfx->bottom_up;
}

/* Moves the start of the picture to the pixel at x and y, rounded toward zero to even coordinates
 * so that the half-size chroma planes stay aligned. All three planes must be initialized, the new
 * start must lie in the buffers, and the products with the pitch and the remaining heights must fit
 * in Sint32. */
void SFX_ShiftYccPtrByPix(SFX_SRCFRM *frm, Sint32 x, Sint32 y) {
    Sint32 cy;
    Sint32 cx;

    y = y / 2 * 2;
    x = x / 2 * 2;
    sfxset_ShiftBufInfByPix(&frm->pln[0], y, x);

    cx = x / 2;
    cy = y / 2;
    sfxset_ShiftBufInfByPix(&frm->pln[1], cy, cx);
    sfxset_ShiftBufInfByPix(&frm->pln[2], cy, cx);
}

static void sfxset_ShiftBufInfByPix(SFX_SRCPLN *pln, Sint32 y, Sint32 x) {
    Uint8 *buf = pln->buf;
    Sint32 pitch = pln->pitch;
    Sint32 height = pln->height;

    pln->buf = buf + y * pitch + x;
    pln->height = height - y;
}
