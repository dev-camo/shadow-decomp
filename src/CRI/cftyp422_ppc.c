/* CRI Sofdec ARGB8888 conversion of YCC 4:2:0 planar frames (cftyp422_ppc.c): the alpha table
 * makers registered with the SFX converter, the paired-single converters into RGBA8 4x4 tiles,
 * the converter entry that picks the plain or the table-driven one, and the initialiser of the
 * static YCC to RGB tables.
 *
 * File, function and table names follow RE4's GameCube symbols, whose functions of these names
 * come in the same order with the same roles; all but CFT_Ycc420plnToArgb8888 (which takes the
 * SFX frame records here, as CFT_Ycc420plnToA256V in cftfx.c does) and
 * CFT_Ycc420plnToArgb8888Init also have the same sizes.
 *
 * Built with -inline auto,deferred like cftfx.c: the compiler emits the functions and lays out
 * .bss in reverse order of their definitions.
 */
#include <stddef.h>

#include "CRI/cft.h"

/* Tables of the static converter, the luma gain and the green and blue contribution of Cb and the
 * red and green contribution of Cr, and gqr_save, where both paired-single converters keep GQR4
 * during a conversion. In reverse order these give the original layout: gqr_save at 0, cr_r at 4,
 * cr_g at 0x404, cb_b at 0x804, cb_g at 0xC04 and the 32-byte aligned y at 0x1020. */
Float32 y[256] __attribute__((aligned(32)));
static Float32 cb_g[256];
Float32 cb_b[256];
Float32 cr_g[256];
Float32 cr_r[256];
Uint32 gqr_save;

/* Clamps a luma ramp value to 0..255. */
#define CFT_CLIP255(x) ((x) < 0.0f ? 0.0f : ((x) > 255.0f ? 255.0f : (x)))

/* Fills the static tables of the paired-single converters: 1.164 * (i - 16) for luma; 1.596 and
 * -0.813 (Cr), -0.392 and 2.017 (Cb) times (i - 128). */
void CFT_Ycc420plnToArgb8888Init(void) {
    Sint32 i;
    Sint32 luma;
    Sint32 chroma;
    Float32 v; /* with the products written into the stores the compiler unrolls the loop */
    Float32 *py = y;
    Float32 *pcb_g = cb_g;
    Float32 *pcb_b = cb_b;
    Float32 *pcr_r = cr_r;
    Float32 *pcr_g = cr_g;

    for (i = 0; i < 256; i++) {
        luma = i - 16;
        chroma = i - 128;
        v = 1.164f * (Float32)luma;
        *py++ = v;
        v = -0.392f * (Float32)chroma;
        *pcb_g++ = v;
        v = 2.017f * (Float32)chroma;
        *pcb_b++ = v;
        v = 1.596f * (Float32)chroma;
        *pcr_r++ = v;
        v = -0.813f * (Float32)chroma;
        *pcr_g++ = v;
    }
}

/* Converter registered with SFX_SetCnvFn: copies the planes and the output record of the frames
 * and runs the converter that uses the conversion table when the argument block has one. */
void CFT_Ycc420plnToArgb8888(const SFX_FRM *frm, const SFX_FRM *dstfrm, const SFX_CNVARG *arg) {
    CFT_YCC420PLN src;
    CFT_ARGBDST dst;

    src.y = frm->pln[0].buf;
    src.cb = frm->pln[1].buf;
    src.cr = frm->pln[2].buf;
    src.ywidth = frm->pln[0].pitch;
    src.cbwidth = frm->pln[1].pitch;
    src.crwidth = frm->pln[2].pitch;
    dst.buf = (Uint32 *)dstfrm->pln[0].buf;
    dst.width = dstfrm->pln[0].width;
    dst.height = dstfrm->pln[0].height;
    dst.pitch = dstfrm->pln[0].pitch;
    if (arg->tbl == NULL) {
        cnvStaticYcc420plnToArgb8888(&src, &dst);
    } else {
        cnvDynamicYcc420plnToArgb8888(&src, &dst, arg->tbl);
    }
}

/* The two paired-single converters write the output as RGBA8 4x4 tiles of 64 bytes: a 32-byte AR
 * half (the alpha and red byte pairs, 8 bytes per pixel row) followed by a 32-byte GB half (the
 * green and blue pairs). A tile takes four luma rows, each read as one big-endian word of four
 * samples, and two rows of Cb and Cr, each read as one halfword of two samples: the high byte
 * serves pixels 0 and 1, the low byte pixels 2 and 3, chroma row 0 serves luma rows 0 and 1 and
 * chroma row 1 luma rows 2 and 3. Red is the luma value plus the Cr red value, green the luma value
 * plus the Cb and Cr green values, blue the luma value plus the Cb blue value. The table values
 * and the static converter's alpha are loaded with lfs, which on the Gekko fills both halves of the
 * paired-single register. The luma values of pixels 0 and 1 and of pixels 2 and 3 are paired, the
 * chroma values added to both halves, and the (alpha, red) and (green, blue) pairs stored with
 * psq_st through GQR4, which the converters set to unsigned 8-bit quantisation with scale 0
 * (0x00040004) and restore from gqr_save at the end.
 * The first luma word and the chroma halfwords of a tile are read before dcbz is applied to the
 * addresses of its two halves, and the table values are looked up again for each pixel row (in the
 * table-driven converter the compiler keeps some of the eight chroma values: it loads three of
 * them again in row 1 and five in row 3).
 *
 * Matching workaround: dcbz stands in asm statements, not as the intrinsic __dcbz. In a function
 * with such a statement the compiler keeps the C code as written, and the original works some
 * chroma table indexes out again for the second pixel row (first at 0x804093FC in the table-driven
 * and at 0x80409994 in the static converter). With the intrinsic each index is worked out once, and
 * the converters are 338 and 311 words instead of 370 and 322. Revisit if a form with __dcbz gives
 * the original code.
 *
 * Matching workaround: the asm statements name f1 and f2 for the two luma pairs of a pixel row. The
 * original writes these two registers only with the ps_merge11 of the luma values (first at
 * 0x80409360 in the table-driven and at 0x80409908 in the static converter), and the variables take
 * f0, f3, f4 and so on in the order of their declaration. With a variable for each pair the
 * compiler uses the two registers for later sums as well and saves 12 registers instead of 14
 * (table-driven) and 9 instead of 11 (static). Revisit if a form with variables gives the original
 * registers.
 *
 * The tile counts (ywidth / 4 tiles per tile row, height / 4 tile rows) and the output skip of
 * (pitch - ywidth) / 4 tiles after each tile row are signed divisions. The plane strides are
 * unsigned divisions that round down: the luma stride is ywidth truncated to a multiple of 4
 * (ywidth 5 steps 4 bytes per row and 12 bytes for three rows) and the chroma stride is cbwidth
 * truncated to a multiple of 2 (cbwidth 3 steps 2 bytes per row and 4 bytes for two rows). crwidth
 * is not read: the Cr plane is stepped with the Cb stride. */

/* Converter with the static tables of CFT_Ycc420plnToArgb8888Init and alpha 255. */
void cnvStaticYcc420plnToArgb8888(const CFT_YCC420PLN *src, const CFT_ARGBDST *dst) {
    /* table values of the four luma samples of a row and of the two chroma samples of a row */
    register Float32 l0, l1, l2, l3;
    register Float32 cb_b0, cb_b1, cr_r0, cr_r1, cr_g0, cb_g0, cr_g1, cb_g1;
    /* the channel values of pixels 0/1 and 2/3, and the two byte pairs of each pixel */
    register __vec2x32float__ red01, red23, grn01, grn23, blu01, blu23;
    register __vec2x32float__ ar0, ar1, ar2, ar3, gb0, gb1, gb2, gb3;
    register Float32 alpha = 255.0f;
    register Uint32 *ar; /* AR half of the tile */
    register Uint32 *gb; /* GB half of the tile */
    register Uint32 zero;
    register Uint32 gqr;
    register Uint32 gqr_u8;
    const Uint32 *yp;
    const Uint16 *cbp;
    const Uint16 *crp;
    Uint32 luma;
    Uint32 cb;
    Uint32 cr;
    Sint32 i;
    Sint32 j;
    const Uint16 *cbrow;
    const Uint16 *crrow;
    /* table indexes, of one luma and one chroma sample at a time */
    Uint32 iy;
    Uint32 icb;
    Uint32 icr;
    Sint32 wblk;
    Sint32 hblk;
    Uint32 ystride; /* luma words per row */
    Uint32 cstride; /* chroma halfwords per row */
    Sint32 dskip;   /* in words, 16 per tile */
    Uint32 *buf;

    // clang-format off
    asm {
        mfspr gqr, GQR4
    }
    // clang-format on
    gqr_save = gqr;
    // clang-format off
    asm {
        li gqr_u8, 4
        oris gqr_u8, gqr_u8, 4
        mtspr GQR4, gqr_u8
    }
    // clang-format on
    zero = 0;
    wblk = src->ywidth / 4;
    hblk = dst->height / 4;
    yp = (const Uint32 *)src->y;
    cbp = (const Uint16 *)src->cb;
    crp = (const Uint16 *)src->cr;
    ystride = src->ywidth / sizeof(Uint32);
    cstride = src->cbwidth / sizeof(Uint16);
    buf = dst->buf;
    ar = buf;
    gb = buf + 8;
    dskip = (dst->pitch - src->ywidth) / 4 * 16;
    cbrow = cbp;
    crrow = crp;
    for (i = 0; i < hblk; i++) {
        cbp = cbrow;
        crp = crrow;
        for (j = 0; j < wblk; j++) {
            /* pixel row 0, with chroma row 0; the plane words are read before the dcbz */
            luma = yp[0];
            cb = cbp[0];
            cr = crp[0];
            // clang-format off
            asm {
                dcbz ar, zero
                dcbz gb, zero
            }
            // clang-format on
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = y[iy];
            iy = (luma >> 16) & 0xFF;
            cr_r0 = cr_r[icr];
            cb_b0 = cb_b[icb];
            cr_g0 = cr_g[icr];
            cb_g0 = cb_g[icb];
            l1 = y[iy];
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = y[iy];
            iy = luma & 0xFF;
            cr_r1 = cr_r[icr];
            cb_b1 = cb_b[icb];
            cr_g1 = cr_g[icr];
            cb_g1 = cb_g[icb];
            l3 = y[iy];
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, alpha, red01
                ps_merge10 ar2, alpha, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, alpha, red01
                ps_merge11 ar3, alpha, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x0(ar), 0, 4
                psq_st ar1, 0x2(ar), 0, 4
                psq_st ar2, 0x4(ar), 0, 4
                psq_st ar3, 0x6(ar), 0, 4
                psq_st gb0, 0x0(gb), 0, 4
                psq_st gb1, 0x2(gb), 0, 4
                psq_st gb2, 0x4(gb), 0, 4
                psq_st gb3, 0x6(gb), 0, 4
            }
            // clang-format on

            /* pixel row 1, with chroma row 0 */
            luma = yp[ystride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = y[iy];
            iy = (luma >> 16) & 0xFF;
            cr_r0 = cr_r[icr];
            cb_b0 = cb_b[icb];
            cr_g0 = cr_g[icr];
            cb_g0 = cb_g[icb];
            l1 = y[iy];
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = y[iy];
            iy = luma & 0xFF;
            cr_r1 = cr_r[icr];
            cb_b1 = cb_b[icb];
            cr_g1 = cr_g[icr];
            cb_g1 = cb_g[icb];
            l3 = y[iy];
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, alpha, red01
                ps_merge10 ar2, alpha, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, alpha, red01
                ps_merge11 ar3, alpha, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x8(ar), 0, 4
                psq_st ar1, 0xa(ar), 0, 4
                psq_st ar2, 0xc(ar), 0, 4
                psq_st ar3, 0xe(ar), 0, 4
                psq_st gb0, 0x8(gb), 0, 4
                psq_st gb1, 0xa(gb), 0, 4
                psq_st gb2, 0xc(gb), 0, 4
                psq_st gb3, 0xe(gb), 0, 4
            }
            // clang-format on

            /* pixel row 2, with chroma row 1 */
            yp += ystride * 2;
            luma = yp[0];
            cb = cbp[cstride];
            cr = crp[cstride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = y[iy];
            iy = (luma >> 16) & 0xFF;
            cr_r0 = cr_r[icr];
            cb_b0 = cb_b[icb];
            cr_g0 = cr_g[icr];
            cb_g0 = cb_g[icb];
            l1 = y[iy];
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = y[iy];
            iy = luma & 0xFF;
            cr_r1 = cr_r[icr];
            cb_b1 = cb_b[icb];
            cr_g1 = cr_g[icr];
            cb_g1 = cb_g[icb];
            l3 = y[iy];
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, alpha, red01
                ps_merge10 ar2, alpha, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, alpha, red01
                ps_merge11 ar3, alpha, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x10(ar), 0, 4
                psq_st ar1, 0x12(ar), 0, 4
                psq_st ar2, 0x14(ar), 0, 4
                psq_st ar3, 0x16(ar), 0, 4
                psq_st gb0, 0x10(gb), 0, 4
                psq_st gb1, 0x12(gb), 0, 4
                psq_st gb2, 0x14(gb), 0, 4
                psq_st gb3, 0x16(gb), 0, 4
            }
            // clang-format on

            /* pixel row 3, with chroma row 1 */
            luma = yp[ystride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = y[iy];
            iy = (luma >> 16) & 0xFF;
            cr_r0 = cr_r[icr];
            cb_b0 = cb_b[icb];
            cr_g0 = cr_g[icr];
            cb_g0 = cb_g[icb];
            l1 = y[iy];
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = y[iy];
            iy = luma & 0xFF;
            cr_r1 = cr_r[icr];
            cb_b1 = cb_b[icb];
            cr_g1 = cr_g[icr];
            cb_g1 = cb_g[icb];
            l3 = y[iy];
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, alpha, red01
                ps_merge10 ar2, alpha, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, alpha, red01
                ps_merge11 ar3, alpha, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x18(ar), 0, 4
                psq_st ar1, 0x1a(ar), 0, 4
                psq_st ar2, 0x1c(ar), 0, 4
                psq_st ar3, 0x1e(ar), 0, 4
                psq_st gb0, 0x18(gb), 0, 4
                psq_st gb1, 0x1a(gb), 0, 4
                psq_st gb2, 0x1c(gb), 0, 4
                psq_st gb3, 0x1e(gb), 0, 4
            }
            // clang-format on

            /* back to pixel row 0, one tile to the right */
            yp++;
            yp -= ystride * 2;
            ar += 16;
            gb += 16;
            cbp++;
            crp++;
        }
        yp += ystride * 3;
        cbrow += cstride * 2;
        crrow += cstride * 2;
        ar += dskip;
        gb += dskip;
    }
    gqr = gqr_save;
    // clang-format off
    asm {
        mtspr GQR4, gqr
    }
    // clang-format on
}

/* Table-driven converter: the values come from the CFT_ARGBENT entries of tbl, the Y entries
 * first, then 256 Cb and 256 Cr entries. The luma value is the red member of the Y entry and the
 * alpha its alpha member; Cr contributes its red and green members, Cb its green and blue
 * members. */
void cnvDynamicYcc420plnToArgb8888(const CFT_YCC420PLN *src, const CFT_ARGBDST *dst,
                                   const Uint8 *tbl) {
    /* table values of the four luma samples of a row (alpha and luma) and of the two chroma
     * samples of a row */
    register Float32 a0, a1, a2, a3, l0, l1, l2, l3;
    register Float32 cb_b0, cb_b1, cr_r0, cr_r1, cr_g0, cb_g0, cr_g1, cb_g1;
    /* the channel values of pixels 0/1 and 2/3, and the two byte pairs of each pixel */
    register __vec2x32float__ red01, red23, grn01, grn23, blu01, blu23;
    register __vec2x32float__ ar0, ar1, ar2, ar3, gb0, gb1, gb2, gb3;
    register Uint32 *ar; /* AR half of the tile */
    register Uint32 *gb; /* GB half of the tile */
    register Uint32 zero;
    register Uint32 gqr;
    register Uint32 gqr_u8;
    const Uint32 *yp;
    const Uint16 *cbp;
    const Uint16 *crp;
    Uint32 luma;
    Uint32 cb;
    Uint32 cr;
    Sint32 i;
    Sint32 j;
    const Uint16 *cbrow;
    const Uint16 *crrow;
    const CFT_ARGBENT *ytbl = (const CFT_ARGBENT *)tbl;
    const CFT_ARGBENT *cbtbl = ytbl + 256;
    const CFT_ARGBENT *crtbl = ytbl + 512;
    /* table indexes, of one luma and one chroma sample at a time */
    Uint32 iy;
    Uint32 icb;
    Uint32 icr;
    Sint32 wblk;
    Sint32 hblk;
    Uint32 ystride; /* luma words per row */
    Uint32 cstride; /* chroma halfwords per row */
    Sint32 dskip;   /* in words, 16 per tile */
    Uint32 *buf;

    // clang-format off
    asm {
        mfspr gqr, GQR4
    }
    // clang-format on
    gqr_save = gqr;
    // clang-format off
    asm {
        li gqr_u8, 4
        oris gqr_u8, gqr_u8, 4
        mtspr GQR4, gqr_u8
    }
    // clang-format on
    zero = 0;
    wblk = src->ywidth / 4;
    hblk = dst->height / 4;
    yp = (const Uint32 *)src->y;
    cbp = (const Uint16 *)src->cb;
    crp = (const Uint16 *)src->cr;
    ystride = src->ywidth / sizeof(Uint32);
    cstride = src->cbwidth / sizeof(Uint16);
    buf = dst->buf;
    ar = buf;
    gb = buf + 8;
    dskip = (dst->pitch - src->ywidth) / 4 * 16;
    cbrow = cbp;
    crrow = crp;
    for (i = 0; i < hblk; i++) {
        cbp = cbrow;
        crp = crrow;
        for (j = 0; j < wblk; j++) {
            /* pixel row 0, with chroma row 0; the plane words are read before the dcbz */
            luma = yp[0];
            cb = cbp[0];
            cr = crp[0];
            // clang-format off
            asm {
                dcbz ar, zero
                dcbz gb, zero
            }
            // clang-format on
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = ytbl[iy].r;
            a0 = ytbl[iy].a;
            iy = (luma >> 16) & 0xFF;
            cr_r0 = crtbl[icr].r;
            cb_b0 = cbtbl[icb].b;
            cr_g0 = crtbl[icr].g;
            cb_g0 = cbtbl[icb].g;
            l1 = ytbl[iy].r;
            a1 = ytbl[iy].a;
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = ytbl[iy].r;
            a2 = ytbl[iy].a;
            iy = luma & 0xFF;
            cr_r1 = crtbl[icr].r;
            cb_b1 = cbtbl[icb].b;
            cr_g1 = crtbl[icr].g;
            cb_g1 = cbtbl[icb].g;
            l3 = ytbl[iy].r;
            a3 = ytbl[iy].a;
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, a0, red01
                ps_merge10 ar2, a2, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, a1, red01
                ps_merge11 ar3, a3, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x0(ar), 0, 4
                psq_st ar1, 0x2(ar), 0, 4
                psq_st ar2, 0x4(ar), 0, 4
                psq_st ar3, 0x6(ar), 0, 4
                psq_st gb0, 0x0(gb), 0, 4
                psq_st gb1, 0x2(gb), 0, 4
                psq_st gb2, 0x4(gb), 0, 4
                psq_st gb3, 0x6(gb), 0, 4
            }
            // clang-format on

            /* pixel row 1, with chroma row 0 */
            luma = yp[ystride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = ytbl[iy].r;
            a0 = ytbl[iy].a;
            iy = (luma >> 16) & 0xFF;
            cr_r0 = crtbl[icr].r;
            cb_b0 = cbtbl[icb].b;
            cr_g0 = crtbl[icr].g;
            cb_g0 = cbtbl[icb].g;
            l1 = ytbl[iy].r;
            a1 = ytbl[iy].a;
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = ytbl[iy].r;
            a2 = ytbl[iy].a;
            iy = luma & 0xFF;
            cr_r1 = crtbl[icr].r;
            cb_b1 = cbtbl[icb].b;
            cr_g1 = crtbl[icr].g;
            cb_g1 = cbtbl[icb].g;
            l3 = ytbl[iy].r;
            a3 = ytbl[iy].a;
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, a0, red01
                ps_merge10 ar2, a2, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, a1, red01
                ps_merge11 ar3, a3, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x8(ar), 0, 4
                psq_st ar1, 0xa(ar), 0, 4
                psq_st ar2, 0xc(ar), 0, 4
                psq_st ar3, 0xe(ar), 0, 4
                psq_st gb0, 0x8(gb), 0, 4
                psq_st gb1, 0xa(gb), 0, 4
                psq_st gb2, 0xc(gb), 0, 4
                psq_st gb3, 0xe(gb), 0, 4
            }
            // clang-format on

            /* pixel row 2, with chroma row 1 */
            yp += ystride * 2;
            luma = yp[0];
            cb = cbp[cstride];
            cr = crp[cstride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = ytbl[iy].r;
            a0 = ytbl[iy].a;
            iy = (luma >> 16) & 0xFF;
            cr_r0 = crtbl[icr].r;
            cb_b0 = cbtbl[icb].b;
            cr_g0 = crtbl[icr].g;
            cb_g0 = cbtbl[icb].g;
            l1 = ytbl[iy].r;
            a1 = ytbl[iy].a;
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = ytbl[iy].r;
            a2 = ytbl[iy].a;
            iy = luma & 0xFF;
            cr_r1 = crtbl[icr].r;
            cb_b1 = cbtbl[icb].b;
            cr_g1 = crtbl[icr].g;
            cb_g1 = cbtbl[icb].g;
            l3 = ytbl[iy].r;
            a3 = ytbl[iy].a;
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, a0, red01
                ps_merge10 ar2, a2, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, a1, red01
                ps_merge11 ar3, a3, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x10(ar), 0, 4
                psq_st ar1, 0x12(ar), 0, 4
                psq_st ar2, 0x14(ar), 0, 4
                psq_st ar3, 0x16(ar), 0, 4
                psq_st gb0, 0x10(gb), 0, 4
                psq_st gb1, 0x12(gb), 0, 4
                psq_st gb2, 0x14(gb), 0, 4
                psq_st gb3, 0x16(gb), 0, 4
            }
            // clang-format on

            /* pixel row 3, with chroma row 1 */
            luma = yp[ystride];
            iy = (luma >> 24) & 0xFF;
            icb = (cb >> 8) & 0xFF;
            icr = (cr >> 8) & 0xFF;
            l0 = ytbl[iy].r;
            a0 = ytbl[iy].a;
            iy = (luma >> 16) & 0xFF;
            cr_r0 = crtbl[icr].r;
            cb_b0 = cbtbl[icb].b;
            cr_g0 = crtbl[icr].g;
            cb_g0 = cbtbl[icb].g;
            l1 = ytbl[iy].r;
            a1 = ytbl[iy].a;
            iy = (luma >> 8) & 0xFF;
            icb = cb & 0xFF;
            icr = cr & 0xFF;
            l2 = ytbl[iy].r;
            a2 = ytbl[iy].a;
            iy = luma & 0xFF;
            cr_r1 = crtbl[icr].r;
            cb_b1 = cbtbl[icb].b;
            cr_g1 = crtbl[icr].g;
            cb_g1 = cbtbl[icb].g;
            l3 = ytbl[iy].r;
            a3 = ytbl[iy].a;
            // clang-format off
            asm {
                ps_add cr_g0, cr_g0, cb_g0
                ps_add cr_g1, cr_g1, cb_g1
                ps_merge11 f1, l0, l1
                ps_merge11 f2, l2, l3
                ps_add red01, f1, cr_r0
                ps_add red23, f2, cr_r1
                ps_add grn01, f1, cr_g0
                ps_add grn23, f2, cr_g1
                ps_add blu01, f1, cb_b0
                ps_add blu23, f2, cb_b1
                ps_merge10 ar0, a0, red01
                ps_merge10 ar2, a2, red23
                ps_merge00 gb0, grn01, blu01
                ps_merge00 gb2, grn23, blu23
                ps_merge11 ar1, a1, red01
                ps_merge11 ar3, a3, red23
                ps_merge11 gb1, grn01, blu01
                ps_merge11 gb3, grn23, blu23
                psq_st ar0, 0x18(ar), 0, 4
                psq_st ar1, 0x1a(ar), 0, 4
                psq_st ar2, 0x1c(ar), 0, 4
                psq_st ar3, 0x1e(ar), 0, 4
                psq_st gb0, 0x18(gb), 0, 4
                psq_st gb1, 0x1a(gb), 0, 4
                psq_st gb2, 0x1c(gb), 0, 4
                psq_st gb3, 0x1e(gb), 0, 4
            }
            // clang-format on

            /* back to pixel row 0, one tile to the right */
            yp++;
            yp -= ystride * 2;
            ar += 16;
            gb += 16;
            cbp++;
            crp++;
        }
        yp += ystride * 3;
        cbrow += cstride * 2;
        crrow += cstride * 2;
        ar += dskip;
        gb += dskip;
    }
    gqr = gqr_save;
    // clang-format off
    asm {
        mtspr GQR4, gqr
    }
    // clang-format on
}

/* The table makers fill tbl with 256 CFT_ARGBENT entries each for Y, Cb and Cr. */

/* Table maker registered with SFX_SetMakeLumiFn: the Cb and Cr entries, and the luma entries with
 * the BT.601 gain and an alpha ramp over the luma values lo..hi. mode (the alpha object's
 * lumi.mode) selects the direction of the ramp: 1 makes the alpha fall from 255 to 0 over the
 * range, any other value makes it rise from 0 to 255. */
void CFT_MakeArgb8888AlpLumiTbl(Sint32 mode, Sint32 lo, Sint32 hi, void *tbl) {
    CFT_ARGBENT *ytbl = tbl;
    CFT_ARGBENT *cbtbl = ytbl + 256;
    CFT_ARGBENT *crtbl = ytbl + 512;
    Sint32 range;
    Float32 scale;
    Sint32 i;

    for (i = 0; i < 256; i++) {
        ytbl[i].b = 0.5f + 1.164f * (Float32)(i - 16);
        ytbl[i].g = 0.5f + 1.164f * (Float32)(i - 16);
        ytbl[i].r = 0.5f + 1.164f * (Float32)(i - 16);
        cbtbl[i].b = 0.5f + 2.017f * (Float32)(i - 128);
        cbtbl[i].g = 0.5f + -0.392f * (Float32)(i - 128);
        cbtbl[i].r = 0.0f;
        cbtbl[i].a = 0.0f;
        crtbl[i].b = 0.0f;
        crtbl[i].g = 0.5f + -0.813f * (Float32)(i - 128);
        crtbl[i].r = 0.5f + 1.596f * (Float32)(i - 128);
        crtbl[i].a = 0.0f;
    }
    range = hi - lo;
    scale = 255.0f / (Float32)range;
    if (mode == 1) {
        for (i = 0; i < 256; i++) {
            if (i < lo) {
                ytbl[i].a = 255.0f;
            } else if (i > hi) {
                ytbl[i].a = 0.0f;
            } else {
                ytbl[i].a = scale * (Float32)(range - (i - lo));
            }
        }
    } else {
        for (i = 0; i < 256; i++) {
            if (i < lo) {
                ytbl[i].a = 0.0f;
            } else if (i > hi) {
                ytbl[i].a = 255.0f;
            } else {
                ytbl[i].a = scale * (Float32)(i - lo);
            }
        }
    }
}

/* Table maker registered with SFX_SetMakeAlp3110Fn: the Cb and Cr entries, and luma entries in
 * three bands with the alpha levels alp0, alp1 and alp2. The colour channels of a luma value i
 * get 0.0 for 0..8, 0.5 + (i - 16) * 255 / 110 (0.5 below 16) for 9..133, and the falling ramp
 * 0.5 + (251 - i) * 255 / 110 (0.5 above 251) for 134..255. */
void CFT_MakeArgb8888Alp3110Tbl(void *tbl, Uint8 alp0, Uint8 alp1, Uint8 alp2) {
    CFT_ARGBENT *ytbl = tbl;
    CFT_ARGBENT *cbtbl = ytbl + 256;
    CFT_ARGBENT *crtbl = ytbl + 512;
    Sint32 i;

    for (i = 0; i < 256; i++) {
        cbtbl[i].b = 0.5f + 2.017f * (Float32)(i - 128);
        cbtbl[i].g = 0.5f + -0.392f * (Float32)(i - 128);
        cbtbl[i].r = 0.0f;
        cbtbl[i].a = 0.0f;
        crtbl[i].b = 0.0f;
        crtbl[i].g = 0.5f + -0.813f * (Float32)(i - 128);
        crtbl[i].r = 0.5f + 1.596f * (Float32)(i - 128);
        crtbl[i].a = 0.0f;
    }
    for (i = 0; i < 9; i++) {
        ytbl[i].b = 0.0f;
        ytbl[i].g = 0.0f;
        ytbl[i].r = 0.0f;
        ytbl[i].a = (Float32)alp0;
    }
    for (i = 9; i < 134; i++) {
        Float32 v = 0.5f + (255.0f / 110.0f) * CFT_CLIP255((Float32)i - 16.0f);
        ytbl[i].b = v;
        ytbl[i].g = v;
        ytbl[i].r = v;
        ytbl[i].a = (Float32)alp1;
    }
    for (i = 134; i < 256; i++) {
        Float32 v = 0.5f + (255.0f / 110.0f) * CFT_CLIP255(251.0f - (Float32)i);
        ytbl[i].b = v;
        ytbl[i].g = v;
        ytbl[i].r = v;
        ytbl[i].a = (Float32)alp2;
    }
}

/* Table maker registered with SFX_SetMakeAlp3211Fn: the Cb and Cr entries, and luma entries in
 * three bands with the alpha levels alp0, alp1 and alp2. The colour channels of a luma value i
 * get the expanded value of luma 0, 0.5 - 16 * 255 / 219, for 0..47, 0.5 + (i - 68) * 255 / 55
 * (0.5 below 68) for 48..129, and the falling ramp 0.5 + (247 - i) * 255 / 111 (0.5 above 247) for
 * 130..255.
 */
void CFT_MakeArgb8888Alp3211Tbl(void *tbl, Uint8 alp0, Uint8 alp1, Uint8 alp2) {
    CFT_ARGBENT *ytbl = tbl;
    CFT_ARGBENT *cbtbl = ytbl + 256;
    CFT_ARGBENT *crtbl = ytbl + 512;
    Sint32 i;

    for (i = 0; i < 256; i++) {
        cbtbl[i].b = 0.5f + 2.017f * (Float32)(i - 128);
        cbtbl[i].g = 0.5f + -0.392f * (Float32)(i - 128);
        cbtbl[i].r = 0.0f;
        cbtbl[i].a = 0.0f;
        crtbl[i].b = 0.0f;
        crtbl[i].g = 0.5f + -0.813f * (Float32)(i - 128);
        crtbl[i].r = 0.5f + 1.596f * (Float32)(i - 128);
        crtbl[i].a = 0.0f;
    }
    for (i = 0; i < 48; i++) {
        ytbl[i].b = -16.0f * (255.0f / 219.0f) + 0.5f;
        ytbl[i].g = -16.0f * (255.0f / 219.0f) + 0.5f;
        ytbl[i].r = -16.0f * (255.0f / 219.0f) + 0.5f;
        ytbl[i].a = (Float32)alp0;
    }
    for (i = 48; i < 130; i++) {
        Float32 v = 0.5f + (255.0f / 55.0f) * CFT_CLIP255((Float32)i - 68.0f);
        ytbl[i].b = v;
        ytbl[i].g = v;
        ytbl[i].r = v;
        ytbl[i].a = (Float32)alp1;
    }
    for (i = 130; i < 256; i++) {
        Float32 v = 0.5f + (255.0f / 111.0f) * CFT_CLIP255(247.0f - (Float32)i);
        ytbl[i].b = v;
        ytbl[i].g = v;
        ytbl[i].r = v;
        ytbl[i].a = (Float32)alp2;
    }
}
