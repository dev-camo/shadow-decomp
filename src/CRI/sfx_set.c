/* CRI Sofdec SFX settings (sfx_set.c): crop of a frame and the settings of a converter handle
 * (division mode, tag information, colour adjustment, output buffer size, component layout).
 *
 * The file name is the one that holds the handle settings in the RE4 GameCube decompilation.
 *
 * The names of SFX_GetSplitField and SFX_GetProgOut are from an unstripped PS2 binary of Sonic
 * Heroes, which gives them for the functions that MWSFD_GetSplitField and MWSFD_GetProgOut call. In
 * the PlayStation 2 release of this game (SLUS-21261) these two call 0x1BDE50 and 0x1BDE60, which
 * return the same members as here.
 */
#include <stddef.h>

#include "CRI/sfx.h"
#include "CRI/sj.h"

/* The same per-plane crop appears three times in sfxcnv_CropFrm (helper and name inferred). */
static inline void sfxcnv_CropPln(SFX_SRCPLN *pln, Sint32 x, Sint32 y) {
    /* Matching workaround: the original reads the height before the buffer pointer on all
     * three planes. With pln->height -= y, MWCC reads it after storing the new pointer.
     * Revisit if the original plane helper is recovered. */
    Sint32 height = pln->height;

    pln->buf = pln->buf + y * pln->pitch + x;
    pln->height = height - y;
}

/* Round toward zero to even coordinates so the half-size chroma planes stay aligned.
 * All three planes must be initialized. Each row start and the cropped origin must be in
 * its buffer, and the pitch products and remaining heights must fit in Sint32. */
void sfxcnv_CropFrm(SFX_SRCFRM *frm, Sint32 x, Sint32 y) {
    Sint32 chromaY;
    Sint32 chromaX;

    y = y / 2 * 2;
    x = x / 2 * 2;
    sfxcnv_CropPln(&frm->pln[0], x, y);

    chromaX = x / 2;
    chromaY = y / 2;
    sfxcnv_CropPln(&frm->pln[1], chromaX, chromaY);
    sfxcnv_CropPln(&frm->pln[2], chromaX, chromaY);
}

Sint32 SFX_GetBottomUp(SFX_OBJ *sfx) {
    return sfx->bottom_up;
}

Sint32 SFX_GetProgOut(SFX_OBJ *sfx) {
    return sfx->field_0x5C;
}

Sint32 SFX_GetSplitField(SFX_OBJ *sfx) {
    return sfx->div_mode;
}

/* The tag information given to SFX_SetTagInf, or NULL and 0 when there is none. */
void SFX_GetTagInf(SFX_OBJ *sfx, Uint8 **tag_ptr, Sint32 *tag_len) {
    if (sfx->taginf_flg != 1) {
        *tag_ptr = NULL;
        *tag_len = 0;
    } else {
        *tag_ptr = sfx->tag_ptr;
        *tag_len = sfx->tag_len;
    }
}

/* Stores the tag information and passes its "SFXZ" part to the Z object. */
void SFX_SetTagInf(SFX_OBJ *sfx, Uint8 *tag_ptr, Sint32 tag_len) {
    SJCK inf;
    SJCK out;
    SFXZ_OBJ *sfxz;

    sfxz = sfx->sfxz;
    sfx->tag_ptr = tag_ptr;
    sfx->tag_len = tag_len;
    inf.data = tag_ptr;
    inf.len = tag_len;
    if (SJ_SearchTag(&inf, "SFXZ", "SFXINFE", &out) == NULL) {
        SFXZ_SetTagInf(sfxz, NULL, 0);
    } else {
        SFXZ_SetTagInf(sfxz, out.data, out.len);
    }
    sfx->taginf_flg = 1;
}

void SFX_SetColAdj(SFX_OBJ *sfx, Sint32 coladj) {
    sfx->coladj = coladj;
}

/* The size of the output buffer; 0 stands for the size of the frame. */
void SFX_SetOutBufSize(SFX_OBJ *sfx, Sint32 width, Sint32 height) {
    sfx->outbuf_width = width;
    sfx->outbuf_height = height;
}

void SFX_SetCompoMode(SFX_OBJ *sfx, Sint32 compo) {
    sfx->compo = compo;
}
