#ifndef CRI_CFT_H
#define CRI_CFT_H

/* CRI CFT (cft_lib.c, cftcoladj.c, cftfx.c, cftyp422_ppc.c): the conversion of colours. */
#include "CRI/cri_xpt.h"
#include "CRI/sfx.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/* planar YCC 4:2:0 source of the tile converters */
typedef struct {
    Uint8 *y;             /* 0x00 */
    Uint8 *cb;            /* 0x04 */
    Uint8 *cr;            /* 0x08 */
    Sint32 ywidth;        /* 0x0C */
    Sint32 cbwidth;       /* 0x10 */
    Sint32 crwidth;       /* 0x14 */
    Sint32 field_0x18[4]; /* 0x18 unknown; the wrapper's stack frame needs the 0x28 size */
} CFT_YCC420PLN;
CHECK_SIZEOF(CFT_YCC420PLN, 0x28);

/* destination of the tile converters */
typedef struct {
    Uint32 *buf;          /* 0x00 */
    Sint32 width;         /* 0x04 */
    Sint32 height;        /* 0x08 */
    Sint32 pitch;         /* 0x0C */
    Sint32 field_0x10[2]; /* 0x10 unknown; the wrapper's stack frame needs the 0x18 size */
} CFT_ARGBDST;
CHECK_SIZEOF(CFT_ARGBDST, 0x18);

/* One entry of the ARGB conversion table: the contribution of a component value to the alpha, red,
 * green and blue channels. The table makers of cftyp422_ppc.c fill 256 entries each for Y, Cb and
 * Cr; CFT_MakeArgb8888ColAdjTbl (cftfx.c) fills the same layout through its Float32 table
 * pointers. */
typedef struct {
    Float32 a;
    Float32 r;
    Float32 g;
    Float32 b;
} CFT_ARGBENT;
CHECK_SIZEOF(CFT_ARGBENT, 0x10);

/* cftcoladj.c */
void CFT_MakeInvConvTableCustom(Uint8 *ytbl, Uint8 *cbtbl, Uint8 *crtbl);
void CFT_MakeInverseMtx3D(Float32 *m, Float32 *inv);

/* cft_lib.c */
void CFT_Init(void);
void CFT_Finish(void);

/* cftyp422_ppc.c */
/* Fills the static YCC to RGB coefficient tables. */
void CFT_Ycc420plnToArgb8888Init(void);
void CFT_Ycc420plnToArgb8888(const SFX_FRM *frm, const SFX_FRM *dstfrm, const SFX_CNVARG *arg);
void CFT_MakeArgb8888AlpLumiTbl(Sint32 mode, Sint32 lo, Sint32 hi, void *tbl);
void CFT_MakeArgb8888Alp3110Tbl(void *tbl, Uint8 alp0, Uint8 alp1, Uint8 alp2);
void CFT_MakeArgb8888Alp3211Tbl(void *tbl, Uint8 alp0, Uint8 alp1, Uint8 alp2);

/* cftfx.c */
void CFT_Ycc420plnToA256V(const SFX_FRM *frm, const SFX_FRM *dstfrm, const SFX_CNVARG *arg);
void CFT_MakeArgb8888ColAdjTbl(void *tbl);

#ifdef __cplusplus
}
#endif

#endif
