/* CRI MPV (mpv_umc.c): builds a macroblock from the reference pictures with the functions of
 * mpv_mc.c (chroma) and mpv_mcy.c (luma), adds the output of the inverse transform and writes it
 * into the frame. Skipped macroblocks are copied. The rows of pixels are added and stored with
 * short paired-single statements.
 *
 * mpvumc_InitOneRef is known from Xenoblade Chronicles. The client of MapleStory 2 has the three
 * functions for the position of a macroblock as mpvumct_CalcOfs, mpvumct_SubMbadr and
 * mpvumct_IncreMbadr. */
#include "CRI/cri_xpt.h"
#include "CRI/mpv.h"

typedef void (*MPVUMC_MCFUNC)(MPVMC *mc);

/* the functions for a block by [MPV_COND_FAST_HALFPEL][vertical half][horizontal half]: 8x8 for
 * chroma, 16x16 for luma */
static MPVUMC_MCFUNC mpvumc_oneref[2][2][2];
static MPVUMC_MCFUNC mpvumc_oneref_y[2][2][2];

/* two chroma rows (one double each) / one luma row (two doubles) from s to d through the
 * temporaries a and b, with and without clearing the destination cache line first; p is the pitch
 * in doubles */
#define MPVUMC_CPY_C2Z(d, s, p, a, b)                                                              \
    do {                                                                                           \
        __dcbz((d), 0);                                                                            \
        (a) = (s)[0];                                                                              \
        __dcbz((d), (p) * 8);                                                                      \
        (b) = (s)[(p)];                                                                            \
        (s) += (p) * 2;                                                                            \
        (d)[0] = (a);                                                                              \
        (d)[(p)] = (b);                                                                            \
        (d) += (p) * 2;                                                                            \
    } while (0)
#define MPVUMC_CPY_C2(d, s, p, a, b)                                                               \
    do {                                                                                           \
        (a) = (s)[0];                                                                              \
        (b) = (s)[(p)];                                                                            \
        (s) += (p) * 2;                                                                            \
        (d)[0] = (a);                                                                              \
        (d)[(p)] = (b);                                                                            \
        (d) += (p) * 2;                                                                            \
    } while (0)
#define MPVUMC_CPY_YZ(d, s, p, a, b)                                                               \
    do {                                                                                           \
        __dcbz((d), 0);                                                                            \
        (a) = (s)[0];                                                                              \
        (b) = (s)[1];                                                                              \
        (s) += (p);                                                                                \
        (d)[0] = (a);                                                                              \
        (d)[1] = (b);                                                                              \
        (d) += (p);                                                                                \
    } while (0)
#define MPVUMC_CPY_Y(d, s, p, a, b)                                                                \
    do {                                                                                           \
        (a) = (s)[0];                                                                              \
        (b) = (s)[1];                                                                              \
        (s) += (p);                                                                                \
        (d)[0] = (a);                                                                              \
        (d)[1] = (b);                                                                              \
        (d) += (p);                                                                                \
    } while (0)

/* four rows of a predicted block (one double each, one behind the other) from s to d through the
 * temporaries a, b, c and e, with and without clearing the destination cache line first; p is the
 * pitch of d in doubles */
#define MPVUMC_CPY_B4Z(d, s, p, a, b, c, e)                                                        \
    do {                                                                                           \
        __dcbz((d), 0);                                                                            \
        (a) = (s)[0];                                                                              \
        (b) = (s)[1];                                                                              \
        (c) = (s)[2];                                                                              \
        (e) = (s)[3];                                                                              \
        (s) += 4;                                                                                  \
        (d)[0] = (a);                                                                              \
        (d) += (p);                                                                                \
        __dcbz((d), 0);                                                                            \
        (d)[0] = (b);                                                                              \
        (d) += (p);                                                                                \
        __dcbz((d), 0);                                                                            \
        (d)[0] = (c);                                                                              \
        (d) += (p);                                                                                \
        __dcbz((d), 0);                                                                            \
        (d)[0] = (e);                                                                              \
        (d) += (p);                                                                                \
    } while (0)
#define MPVUMC_CPY_B4(d, s, p, a, b, c, e)                                                         \
    do {                                                                                           \
        (a) = (s)[0];                                                                              \
        (b) = (s)[1];                                                                              \
        (c) = (s)[2];                                                                              \
        (e) = (s)[3];                                                                              \
        (s) += 4;                                                                                  \
        (d)[0] = (a);                                                                              \
        (d) += (p);                                                                                \
        (d)[0] = (b);                                                                              \
        (d) += (p);                                                                                \
        (d)[0] = (c);                                                                              \
        (d) += (p);                                                                                \
        (d)[0] = (e);                                                                              \
        (d) += (p);                                                                                \
    } while (0)

/* One row of a block, eight pixels in four pairs. blk is a row of the IDCT output (16 bits a
 * value), ref, ref0 and ref1 are rows of predictions and p is the row of the output frame (8 bits
 * a pixel). The quantisation registers do the conversion and the clipping (MPVUMC_SetGqr). */

// clang-format off
/* p = blk */
#define MPVUMC_STORE_ROW(blk, p)                                                                   \
    asm {                                                                                          \
        psq_l f0, 0x0(blk), 0, 3;                                                                  \
        psq_l f1, 0x4(blk), 0, 3;                                                                  \
        psq_l f2, 0x8(blk), 0, 3;                                                                  \
        psq_l f3, 0xc(blk), 0, 3;                                                                  \
        psq_st f0, 0x0(p), 0, 3;                                                                   \
        psq_st f1, 0x2(p), 0, 3;                                                                   \
        psq_st f2, 0x4(p), 0, 3;                                                                   \
        psq_st f3, 0x6(p), 0, 3                                                                    \
    }

/* p = ref + blk */
#define MPVUMC_ADD_ROW(blk, ref, p)                                                                \
    asm {                                                                                          \
        psq_l f0, 0x0(blk), 0, 3;                                                                  \
        psq_l f4, 0x0(ref), 0, 4;                                                                  \
        psq_l f1, 0x4(blk), 0, 3;                                                                  \
        psq_l f5, 0x2(ref), 0, 4;                                                                  \
        psq_l f2, 0x8(blk), 0, 3;                                                                  \
        psq_l f6, 0x4(ref), 0, 4;                                                                  \
        psq_l f3, 0xc(blk), 0, 3;                                                                  \
        psq_l f7, 0x6(ref), 0, 4;                                                                  \
        ps_add f0, f0, f4;                                                                         \
        ps_add f1, f1, f5;                                                                         \
        ps_add f2, f2, f6;                                                                         \
        ps_add f3, f3, f7;                                                                         \
        psq_st f0, 0x0(p), 0, 4;                                                                   \
        psq_st f1, 0x2(p), 0, 4;                                                                   \
        psq_st f2, 0x4(p), 0, 4;                                                                   \
        psq_st f3, 0x6(p), 0, 4                                                                    \
    }

/* p = (ref0 + ref1 + 1) / 2; f8 is 1.0 */
#define MPVUMC_AVE_ROW(ref0, ref1, p)                                                              \
    asm {                                                                                          \
        psq_l f0, 0x0(ref0), 0, 4;                                                                 \
        psq_l f4, 0x0(ref1), 0, 4;                                                                 \
        psq_l f1, 0x2(ref0), 0, 4;                                                                 \
        psq_l f5, 0x2(ref1), 0, 4;                                                                 \
        psq_l f2, 0x4(ref0), 0, 4;                                                                 \
        psq_l f6, 0x4(ref1), 0, 4;                                                                 \
        psq_l f3, 0x6(ref0), 0, 4;                                                                 \
        psq_l f7, 0x6(ref1), 0, 4;                                                                 \
        ps_add f0, f0, f4;                                                                         \
        ps_add f1, f1, f5;                                                                         \
        ps_add f2, f2, f6;                                                                         \
        ps_add f3, f3, f7;                                                                         \
        ps_add f0, f0, f8;                                                                         \
        ps_add f1, f1, f8;                                                                         \
        ps_add f2, f2, f8;                                                                         \
        ps_add f3, f3, f8;                                                                         \
        psq_st f0, 0x0(p), 0, 5;                                                                   \
        psq_st f1, 0x2(p), 0, 5;                                                                   \
        psq_st f2, 0x4(p), 0, 5;                                                                   \
        psq_st f3, 0x6(p), 0, 5                                                                    \
    }

/* p = (ref0 + ref1 + 1) / 2 + blk; f8 is 1.0 */
#define MPVUMC_AVE_ADD_ROW(blk, ref0, ref1, p)                                                     \
    asm {                                                                                          \
        psq_l f0, 0x0(ref0), 0, 4;                                                                 \
        psq_l f4, 0x0(ref1), 0, 4;                                                                 \
        psq_l f1, 0x2(ref0), 0, 4;                                                                 \
        psq_l f5, 0x2(ref1), 0, 4;                                                                 \
        psq_l f2, 0x4(ref0), 0, 4;                                                                 \
        psq_l f6, 0x4(ref1), 0, 4;                                                                 \
        psq_l f3, 0x6(ref0), 0, 4;                                                                 \
        psq_l f7, 0x6(ref1), 0, 4;                                                                 \
        ps_add f0, f0, f4;                                                                         \
        ps_add f1, f1, f5;                                                                         \
        ps_add f2, f2, f6;                                                                         \
        ps_add f3, f3, f7;                                                                         \
        psq_l f4, 0x0(blk), 0, 5;                                                                  \
        psq_l f5, 0x4(blk), 0, 5;                                                                  \
        psq_l f6, 0x8(blk), 0, 5;                                                                  \
        psq_l f7, 0xc(blk), 0, 5;                                                                  \
        ps_add f0, f0, f8;                                                                         \
        ps_add f1, f1, f8;                                                                         \
        ps_add f2, f2, f8;                                                                         \
        ps_add f3, f3, f8;                                                                         \
        ps_add f0, f0, f4;                                                                         \
        ps_add f1, f1, f5;                                                                         \
        ps_add f2, f2, f6;                                                                         \
        ps_add f3, f3, f7;                                                                         \
        psq_st f0, 0x0(p), 0, 5;                                                                   \
        psq_st f1, 0x2(p), 0, 5;                                                                   \
        psq_st f2, 0x4(p), 0, 5;                                                                   \
        psq_st f3, 0x6(p), 0, 5                                                                    \
    }
// clang-format on

/* the output block pointers of the current macroblock in the output frame (two chroma blocks,
 * four luma blocks) */
#define MPVUMC_SET_OUT_BLOCKS(mpv, ob, cofs, yofs, ypitch)                                         \
    do {                                                                                           \
        (ob)->oi[0].p = (mpv)->out.pln[0] + (cofs);                                                \
        (ob)->oi[1].p = (mpv)->out.pln[1] + (cofs);                                                \
        (ob)->oi[2].p = (mpv)->out.pln[2] + (yofs);                                                \
        (ob)->oi[3].p = (Uint8 *)(ob)->oi[2].p + 8;                                                \
        (ob)->oi[4].p = (Uint8 *)(ob)->oi[2].p + (ypitch) * 8;                                     \
        (ob)->oi[5].p = (Uint8 *)(ob)->oi[4].p + 8;                                                \
    } while (0)

static void mpvumc_InitOneRef(void);
static void mpvumc_OutputIntra6blk(Sint16 *blk, MPVCMC_OUTBLK *ob, Uint8 *clip);
static void mpvumc_OneReadMb(MPV_OBJ *mpv, Uint8 *dst, Sint32 *ofs, MPV_RFB *rfb, MPV_MV *mv);
static void mpvumc_OneMakeMb(MPVMC_WORK *wk, MPVCMC_OUTBLK *ob, Sint32 cbp);
static void mpvumc_BiMakeMb(MPVMC_WORK *wk, MPVCMC_OUTBLK *ob, Sint32 cbp);
static void mpvumc_PpicSkipMb(Sint32 *ofs, MPV_RFB *src, MPV_RFB *dst);
static void mpvumc_CalcOfs(MPV_OBJ *mpv, Sint32 *ofs, MPV_RFB *rfb);
static void mpvumc_SubMbadr(MPV_OBJ *mpv, Sint32 n);
static void mpvumc_IncreMbadr(MPV_OBJ *mpv);

void MPVUMC_Init(void) {
    mpvumc_InitOneRef();
}

/* The half-pel kernel tables of both block sizes; with MPV_COND_FAST_HALFPEL the
 * four-point entry is replaced by the vertical kernel. */
static void mpvumc_InitOneRef(void) {
    mpvumc_oneref[0][0][0] = MPVMC08_OneRef1p_TuneC;
    mpvumc_oneref[0][0][1] = MPVMC08_OneRefH2_TuneC;
    mpvumc_oneref[0][1][0] = MPVMC08_OneRefV2_TuneC;
    mpvumc_oneref[0][1][1] = MPVMC08_OneRef4p_TuneC;
    mpvumc_oneref[1][0][0] = MPVMC08_OneRef1p_TuneC;
    mpvumc_oneref[1][0][1] = MPVMC08_OneRefH2_TuneC;
    mpvumc_oneref[1][1][0] = MPVMC08_OneRefV2_TuneC;
    mpvumc_oneref[1][1][1] = MPVMC08_OneRefV2_TuneC;
    mpvumc_oneref_y[0][0][0] = MPVMC16_OneRef1p_TuneC;
    mpvumc_oneref_y[0][0][1] = MPVMC16_OneRefH2_TuneC;
    mpvumc_oneref_y[0][1][0] = MPVMC16_OneRefV2_TuneC;
    mpvumc_oneref_y[0][1][1] = MPVMC16_OneRef4p_TuneC;
    mpvumc_oneref_y[1][0][0] = MPVMC16_OneRef1p_TuneC;
    mpvumc_oneref_y[1][0][1] = MPVMC16_OneRefH2_TuneC;
    mpvumc_oneref_y[1][1][0] = MPVMC16_OneRefV2_TuneC;
    mpvumc_oneref_y[1][1][1] = MPVMC16_OneRefV2_TuneC;
}

/* Nothing to release. */
void MPVUMC_Finish(void) {}

/* The output frame planes in frm.buf from the picture size: luma first, then the two chroma
 * planes; the pitches are the macroblock-rounded widths rounded up to 32 bytes. */
void MPVUMC_InitOutRfb(MPV_OBJ *mpv) {
    Sint32 w = mpv->picatr.width;
    Sint32 h = mpv->picatr.height;
    Sint32 mbw;
    Sint32 mbh;
    Sint32 yw;
    Sint32 ypitch;
    Sint32 cpitch;
    Sint32 yh;
    Uint8 *buf = mpv->frm.buf;

    mbw = (w + 15) / 16;
    yw = mbw * 16;
    ypitch = (yw + 31) / 32 * 32;
    cpitch = (yw / 2 + 31) / 32 * 32;
    mpv->out.ypitch = ypitch;
    mpv->out.cpitch = cpitch;
    mbh = (h + 15) / 16;
    yh = mbh * 16;
    mpv->out.pln[2] = buf;
    mpv->out.pln[0] = mpv->out.pln[2] + yh * ypitch;
    mpv->out.pln[1] = mpv->out.pln[0] + yh / 2 * cpitch;
}

/* Nothing to do at the end of a frame. */
void MPVUMC_EndOfFrame(MPV_OBJ *mpv) {}

/* GQR4: unsigned 8-bit loads and stores; GQR3: signed 16-bit loads, unsigned 8-bit stores; GQR5:
 * as GQR3 with scale -1 (loads doubled, stores halved). */
void MPVUMC_SetGqr(void) {
    // clang-format off
    asm {
        li r0, 0x4
        oris r0, r0, 0x4
        mtspr GQR4, r0
        li r0, 0x4
        oris r0, r0, 0x7
        mtspr GQR3, r0
        li r0, 0x3f04
        oris r0, r0, 0x3f07
        mtspr GQR5, r0
    }
    // clang-format on
}

/* Intra macroblock: the IDCT output stored into the output frame. */
void MPVUMC_Intra(MPV_OBJ *mpv) {
    Sint32 ofs[2];
    Sint32 ypitch;
    MPVCMC_OUTBLK *ob;

    mpvumc_CalcOfs(mpv, ofs, &mpv->out);
    ypitch = mpv->out.ypitch;
    ob = &mpv->ob_rt;
    MPVUMC_SET_OUT_BLOCKS(mpv, ob, ofs[0], ofs[1], ypitch);
    mpvumc_OutputIntra6blk(mpv->mcbuf[0], ob, mpv->clip_base);
}

/* Stores the six IDCT blocks of an intra macroblock through ob as 8-bit pixels (GQR3: signed
 * 16-bit loads, saturating unsigned 8-bit stores); clip is not read. */
static void mpvumc_OutputIntra6blk(register Sint16 *blk, MPVCMC_OUTBLK *ob, Uint8 *clip) {
    MPVCMC_REF *oi = ob->oi;
    Sint32 i;
    Sint32 j;
    register Sint32 n;
    register Uint8 *p;

    for (i = 6; i > 0; i--) {
        p = oi->p;
        n = oi->n;
        oi++;
        if (((Uint32)p & 0x1F) == 0) {
            for (j = 0; j < 8; j++) {
                __dcbz(p, 0);
                MPVUMC_STORE_ROW(blk, p);
                blk += 8;
                p += n;
            }
        } else {
            for (j = 0; j < 8; j++) {
                MPVUMC_STORE_ROW(blk, p);
                blk += 8;
                p += n;
            }
        }
    }
}

/* Forward-predicted macroblock: the frm.rfb[0] prediction plus the IDCT output. */
void MPVUMC_Forward(MPV_OBJ *mpv) {
    Sint32 ofs[2];
    MPVMC_WORK *wk = &mpv->mc.wk;
    MPVCMC_OUTBLK *ob;

    mpvumc_OneReadMb(mpv, wk->work, ofs, &mpv->frm.rfb[0], &mpv->fwd);
    ob = &mpv->ob_rt;
    MPVUMC_SET_OUT_BLOCKS(mpv, ob, ofs[0], ofs[1], mpv->out.ypitch);
    mpvumc_OneMakeMb(wk, ob, mpv->cbp_code);
}

/* Backward-predicted macroblock: the frm.rfb[1] prediction plus the IDCT output. */
void MPVUMC_Backward(MPV_OBJ *mpv) {
    Sint32 ofs[2];
    MPVMC_WORK *wk = &mpv->mc.wk;
    MPVCMC_OUTBLK *ob;

    mpvumc_OneReadMb(mpv, wk->work, ofs, &mpv->frm.rfb[1], &mpv->bwd);
    ob = &mpv->ob_rt;
    MPVUMC_SET_OUT_BLOCKS(mpv, ob, ofs[0], ofs[1], mpv->out.ypitch);
    mpvumc_OneMakeMb(wk, ob, mpv->cbp_code);
}

/* Bidirectional macroblock: the frm.rfb[0] prediction with the forward vector and the frm.rfb[1]
 * prediction with the backward vector, averaged and added to the IDCT output. */
void MPVUMC_BiDirect(MPV_OBJ *mpv) {
    Sint32 ofs[2];
    MPV_RFB *rfb = mpv->frm.rfb;
    MPVMC_WORK *wk = &mpv->mc.wk;
    MPVCMC_OUTBLK *ob;

    mpvumc_OneReadMb(mpv, wk->work, ofs, rfb, &mpv->fwd);
    mpvumc_OneReadMb(mpv, wk->work2, ofs, rfb + 1, &mpv->bwd);
    ob = &mpv->ob_rt;
    MPVUMC_SET_OUT_BLOCKS(mpv, ob, ofs[0], ofs[1], mpv->out.ypitch);
    mpvumc_BiMakeMb(wk, ob, mpv->cbp_code);
}

/* One reference's prediction of the current macroblock into dst (two 8x8 chroma blocks, then the
 * 16x16 luma block) through the half-pel kernels selected by the motion vector; ofs[] receives
 * the macroblock's chroma and luma offsets in the frame. */
static void mpvumc_OneReadMb(MPV_OBJ *mpv, Uint8 *dst, Sint32 *ofs, MPV_RFB *rfb, MPV_MV *mv) {
    Sint32 cpitch = rfb->cpitch;
    Sint32 ypitch = rfb->ypitch;
    Sint32 mode = mpv->cond[MPV_COND_FAST_HALFPEL];
    Sint32 vx;
    Sint32 vy;
    Sint32 cpos;
    Sint32 ypos;
    MPVMC *mc = &mpv->mc;
    MPVUMC_MCFUNC fn_c;
    MPVUMC_MCFUNC fn_y;
    Sint32 yhx;
    Sint32 chx;
    Uint8 *src;

    mpvumc_CalcOfs(mpv, ofs, rfb);
    vx = mv->vec[0];
    vy = mv->vec[1];
    ypos = ofs[1] + (vx >> 1) + (vy >> 1) * ypitch;
    yhx = vx & 1;
    fn_y = mpvumc_oneref_y[mode][vy & 1][yhx];

    /* the chroma planes have half the size */
    vx /= 2;
    vy /= 2;
    cpos = ofs[0] + (vx >> 1) + (vy >> 1) * cpitch;
    chx = vx & 1;
    fn_c = mpvumc_oneref[mode][vy & 1][chx];

    /* only the diagonal average of the vertical kernel has its second row one pixel further on */
    chx &= mode;
    yhx &= mode;

    mc->stride = cpitch;
    mc->dst = (Uint32 *)dst;
    src = rfb->pln[0] + cpos;
    mc->src = src;
    mc->src2 = src + cpitch + chx;
    fn_c(mc);

    mc->dst = (Uint32 *)(dst + 0x40);
    src = rfb->pln[1] + cpos;
    mc->src = src;
    mc->src2 = src + cpitch + chx;
    fn_c(mc);

    mc->stride = ypitch;
    mc->dst = (Uint32 *)(dst + 0x80);
    src = rfb->pln[2] + ypos;
    mc->src = src;
    /* Matching workaround: the brackets. The original adds yhx to src first; without them, as in
     * the two sums for chroma, 8 words differ. On Xbox (0x401C00) the three sums have the same
     * order. Revisit when one form gives the original's code for all of them. */
    mc->src2 = src + (ypitch + yhx);
    fn_y(mc);
}

/* Adds the IDCT blocks (wk->buf0) of the blocks coded in cbp to the prediction (wk->work) and
 * stores the six blocks through ob. The sign bit of cbp belongs to the current block; one that is
 * not coded is copied. */
static void mpvumc_OneMakeMb(MPVMC_WORK *wk, MPVCMC_OUTBLK *ob, Sint32 cbp) {
    register Sint16 *blk = wk->buf0;
    register Uint8 *ref = wk->work;
    register Uint8 *p;
    MPVCMC_REF *oi = ob->oi;
    register Sint32 n;
    Sint16 *next;
    Sint32 i;
    Sint32 j;
    Float64 *s;
    Float64 *d;
    Sint32 pitch;
    Float64 a;
    Float64 b;
    Float64 c;
    Float64 e;

    for (i = 0; i < 6; i++) {
        p = oi->p;
        n = oi->n;
        oi++;
        if (cbp >= 0) {
            /* Matching workaround: the next block has a pointer of its own. With `blk += 64;` the
             * compiler puts this addition behind the shift for the pitch. Revisit when a form with
             * one pointer gives the original's order. */
            next = blk + 64;
            s = (Float64 *)ref;
            d = (Float64 *)p;
            pitch = n / sizeof(Float64);
            if (((Uint32)p & 0x1F) == 0) {
                MPVUMC_CPY_B4Z(d, s, pitch, a, b, c, e);
                MPVUMC_CPY_B4Z(d, s, pitch, a, b, c, e);
            } else {
                MPVUMC_CPY_B4(d, s, pitch, a, b, c, e);
                MPVUMC_CPY_B4(d, s, pitch, a, b, c, e);
            }
            ref += 64;
            blk = next;
        } else {
            if (((Uint32)p & 0x1F) == 0) {
                for (j = 0; j < 8; j++) {
                    __dcbz(p, 0);
                    MPVUMC_ADD_ROW(blk, ref, p);
                    p += n;
                    ref += 8;
                    blk += 8;
                }
            } else {
                for (j = 0; j < 8; j++) {
                    MPVUMC_ADD_ROW(blk, ref, p);
                    p += n;
                    ref += 8;
                    blk += 8;
                }
            }
        }
        cbp <<= 1;
    }
}

/* Averages the two predictions (wk->work, wk->work2) of the macroblock, adds the IDCT blocks
 * (wk->buf0) of the blocks coded in cbp and stores the six blocks through ob. The sign bit of cbp
 * belongs to the current block. */
static void mpvumc_BiMakeMb(MPVMC_WORK *wk, MPVCMC_OUTBLK *ob, Sint32 cbp) {
    static const Float32 const_mem = 1.0f;
    register const Float32 *one = &const_mem;
    register Uint8 *ref0;
    register Uint8 *ref1;
    register Sint16 *blk;
    register Uint8 *p;
    register Sint32 n;
    MPVCMC_REF *oi;
    Sint32 i;
    Sint32 j;

    blk = wk->buf0;
    ref0 = wk->work;
    ref1 = wk->work2;
    oi = ob->oi;
    // clang-format off
    asm {
        psq_l f8, 0x0(one), 1, 0
        ps_merge11 f8, f8, f8
    }
    // clang-format on
    for (i = 0; i < 6; i++) {
        p = oi->p;
        n = oi->n;
        oi++;
        if (cbp >= 0) {
            if (((Uint32)p & 0x1F) == 0) {
                blk += 64;
                for (j = 0; j < 8; j++) {
                    __dcbz(p, 0);
                    MPVUMC_AVE_ROW(ref0, ref1, p);
                    p += n;
                    ref0 += 8;
                    ref1 += 8;
                }
            } else {
                blk += 64;
                for (j = 0; j < 8; j++) {
                    MPVUMC_AVE_ROW(ref0, ref1, p);
                    p += n;
                    ref0 += 8;
                    ref1 += 8;
                }
            }
        } else {
            if (((Uint32)p & 0x1F) == 0) {
                for (j = 0; j < 8; j++) {
                    __dcbz(p, 0);
                    MPVUMC_AVE_ADD_ROW(blk, ref0, ref1, p);
                    p += n;
                    ref0 += 8;
                    ref1 += 8;
                    blk += 8;
                }
            } else {
                for (j = 0; j < 8; j++) {
                    MPVUMC_AVE_ADD_ROW(blk, ref0, ref1, p);
                    p += n;
                    ref0 += 8;
                    ref1 += 8;
                    blk += 8;
                }
            }
        }
        cbp <<= 1;
    }
}

/* P picture: the n - 1 macroblocks skipped before the current one are copied from frm.rfb[0] to
 * frm.rfb[1]. */
void MPVUMC_PpicSkipped(MPV_OBJ *mpv, Sint32 n) {
    Sint32 mb_end;
    MPV_RFB *src;
    MPV_RFB *dst;
    Sint32 ofs[2];

    src = &mpv->frm.rfb[0];
    mb_end = mpv->mb_addr;
    dst = src + 1;
    mpvumc_SubMbadr(mpv, n);
    while (mpv->mb_addr < mb_end) {
        mpvumc_CalcOfs(mpv, ofs, src);
        mpvumc_PpicSkipMb(ofs, src, dst);
        mpvumc_IncreMbadr(mpv);
    }
}

/* Copies the macroblock at ofs[] (chroma, luma offset) from src to dst, two chroma rows or one
 * luma row per step, clearing each destination cache line first when the offset is 32-byte
 * aligned. */
static void mpvumc_PpicSkipMb(Sint32 *ofs, MPV_RFB *src, MPV_RFB *dst) {
    Sint32 p;
    Float64 *s;
    Float64 *d;
    Float64 a;
    Float64 b;

    p = dst->cpitch / 8;
    if ((ofs[0] & 0x1f) == 0) {
        s = (Float64 *)(src->pln[0] + ofs[0]);
        d = (Float64 *)(dst->pln[0] + ofs[0]);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        s = (Float64 *)(src->pln[1] + ofs[0]);
        d = (Float64 *)(dst->pln[1] + ofs[0]);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
        MPVUMC_CPY_C2Z(d, s, p, a, b);
    } else {
        s = (Float64 *)(src->pln[0] + ofs[0]);
        d = (Float64 *)(dst->pln[0] + ofs[0]);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
        s = (Float64 *)(src->pln[1] + ofs[0]);
        d = (Float64 *)(dst->pln[1] + ofs[0]);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
        MPVUMC_CPY_C2(d, s, p, a, b);
    }
    p = dst->ypitch / 8;
    if ((ofs[1] & 0x1f) == 0) {
        s = (Float64 *)(src->pln[2] + ofs[1]);
        d = (Float64 *)(dst->pln[2] + ofs[1]);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
        MPVUMC_CPY_YZ(d, s, p, a, b);
    } else {
        s = (Float64 *)(src->pln[2] + ofs[1]);
        d = (Float64 *)(dst->pln[2] + ofs[1]);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
        MPVUMC_CPY_Y(d, s, p, a, b);
    }
}

/* B picture: the n - 1 macroblocks skipped before the current one repeat the previous
 * macroblock's prediction (mc_func[0]) without a residual. */
void MPVUMC_BpicSkipped(MPV_OBJ *mpv, Sint32 n) {
    Sint32 mb_end;
    void (*func)(MPV_OBJ *mpv);

    mpv->cbp_code = 0;
    mb_end = mpv->mb_addr;
    func = mpv->mc_func[0];
    mpvumc_SubMbadr(mpv, n);
    while (mpv->mb_addr < mb_end) {
        func(mpv);
        mpvumc_IncreMbadr(mpv);
    }
}

/* The place of the current macroblock in a frame with the pitches of rfb: ofs[0] in the chroma
 * planes, ofs[1] in the luma plane. */
static void mpvumc_CalcOfs(MPV_OBJ *mpv, Sint32 *ofs, MPV_RFB *rfb) {
    Sint32 y8 = mpv->mb_y * 8;
    Sint32 y16 = y8 * 2;
    Sint32 x8 = mpv->mb_x * 8;
    Sint32 x16 = x8 * 2;

    ofs[0] = x8 + y8 * rfb->cpitch;
    ofs[1] = x16 + y16 * rfb->ypitch;
}

/* Takes the position back to the first of the n - 1 macroblocks skipped before the current one.
 * (Xbox 0x401B10) */
static void mpvumc_SubMbadr(MPV_OBJ *mpv, Sint32 n) {
    mpv->mb_addr -= n - 1;
    mpv->mb_x -= n - 1;
    while (mpv->mb_x < 0) {
        mpv->mb_x += mpv->picatr.mb_width;
        mpv->mb_y--;
    }
}

/* Moves the position on by one macroblock. */
static void mpvumc_IncreMbadr(MPV_OBJ *mpv) {
    mpv->mb_x++;
    if (mpv->mb_x >= mpv->picatr.mb_width) {
        mpv->mb_x = 0;
        mpv->mb_y++;
    }
    mpv->mb_addr++;
}
