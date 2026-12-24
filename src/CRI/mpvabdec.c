/* CRI MPV (mpvabdec.c): decodes the coefficients of a block: the variable-length codes (table B.5
 * of MPEG-1), the dequantisation and the zigzag order. The loop looks at the next 8 bits and has a
 * case for each of the 256 values, which decodes up to two coefficients and an end of block behind
 * them. Longer codes are looked up in the tables of mpv_vlc.c. */
#include "CRI/cri_xpt.h"
#include "CRI/mpv.h"
#include "CRI/mpv_bit.h"

/* Stores the coefficient at prm->idx. `lv` is its level as MPVABDEC_LEVEL gives it. After the
 * quantisation an even value becomes the next odd one towards 0, as MPEG-1 prescribes. scale_tbl
 * has the factors of the inverse transform. */
#define MPVABDEC_STORE(lv, sgn)                                                                    \
    do {                                                                                           \
        val = (((lv) * prm->qscale * prm->iqm[prm->idx]) >> 4) - 1;                                \
        val |= 1;                                                                                  \
        coef = val;                                                                                \
        if (sgn) {                                                                                 \
            coef = -coef;                                                                          \
        }                                                                                          \
        prm->dst[prm->idx] = (Float32)coef * mpv->scale_tbl[prm->idx];                             \
    } while (0)

/* the next coefficient, behind `run` zeros */
#define MPVABDEC_COEF(run, level, sgn)                                                             \
    do {                                                                                           \
        zz += (run) + 1;                                                                           \
        prm->idx = *zz;                                                                            \
        MPVABDEC_STORE(MPVABDEC_LEVEL(level), sgn);                                                \
    } while (0)

/* the same for a coefficient that is in prm->run, prm->level and prm->sign */
#define MPVABDEC_STORE_RL()                                                                        \
    do {                                                                                           \
        lv = MPVABDEC_LEVEL(prm->level);                                                           \
        MPVABDEC_STORE(lv, prm->sign);                                                             \
    } while (0)

#define MPVABDEC_COEF_RL()                                                                         \
    do {                                                                                           \
        zz += prm->run + 1;                                                                        \
        prm->idx = *zz;                                                                            \
        MPVABDEC_STORE_RL();                                                                       \
    } while (0)

/* Codes of 11 to 17 bits: 6 to 11 zeros, a 1, the index into the table (4 bits, 3 in the shortest
 * codes) and the sign. `rl` is the entry of the table, and `bits` ends with the sign. */
#define MPVABDEC_RL(bits)                                                                          \
    do {                                                                                           \
        prm->run = (Uint8)rl;                                                                      \
        prm->level = (Sint8)(rl >> 8);                                                             \
        prm->sign = (bits) & 1;                                                                    \
    } while (0)

/* In the macros below, `code` is without the first bit of the code, which is a 0. */

/* the table entry of a code of 15 to 17 bits */
#define MPVABDEC_RL0()                                                                             \
    do {                                                                                           \
        if ((Sint32)(code << 8) < 0) {                                                             \
            code = (code >> 18) & 0x1F;                                                            \
            prm->len = 15;                                                                         \
            rl = mpv->rl_0a[code >> 1];                                                            \
        } else if ((Sint32)(code << 9) < 0) {                                                      \
            code = (code >> 17) & 0x1F;                                                            \
            prm->len = 16;                                                                         \
            rl = mpv->rl_0b[code >> 1];                                                            \
        } else {                                                                                   \
            code = (code >> 16) & 0x1F;                                                            \
            prm->len = 17;                                                                         \
            rl = mpv->rl_0c[code >> 1];                                                            \
        }                                                                                          \
    } while (0)

/* The escape code has 6 bits and is followed by the run (6 bits) and the level (8 bits). When these
 * 8 bits are 0x00 or 0x80, the level has 8 more. */
#define MPVABDEC_ESCAPE()                                                                          \
    do {                                                                                           \
        level = (Uint16)(code >> 11) >> 2;                                                         \
        prm->run = (Sint8)((Uint32)level >> 8);                                                    \
        level = (Sint8)level;                                                                      \
        prm->len = 20;                                                                             \
        if ((level & 0x7F) == 0) {                                                                 \
            level = (level << 1) | (Uint8)(code >> 5);                                             \
            prm->len += 8;                                                                         \
        }                                                                                          \
        if (level < 0) {                                                                           \
            level = -level;                                                                        \
            prm->sign = 1;                                                                         \
        } else {                                                                                   \
            prm->sign = 0;                                                                         \
        }                                                                                          \
        prm->level = level;                                                                        \
    } while (0)

/* a code of up to 9 bits with the sign; `idx` are the 7 bits behind the first */
#define MPVABDEC_RL8(idx)                                                                          \
    do {                                                                                           \
        rl = mpv->rl_8[idx];                                                                       \
        prm->run = (Uint8)rl;                                                                      \
        if (prm->run != MPV_RUN_ESCAPE) {                                                          \
            prm->len = rl >> 16;                                                                   \
            prm->level = (Sint8)(rl >> 8);                                                         \
            code >>= 33 - prm->len;                                                                \
            prm->sign = code & 1;                                                                  \
        } else {                                                                                   \
            MPVABDEC_ESCAPE();                                                                     \
        }                                                                                          \
    } while (0)

/* Decodes the coefficients up to the end of the block. The cases that continue are in the order of
 * the codes; those behind them end with the end of the block (10). */
#define MPVABDEC_AC_LOOP()                                                                         \
    for (;;) {                                                                                     \
        MPVBIT_PEEK32(code);                                                                       \
        switch (code >> 24) {                                                                      \
        case 0xFC:                                                                                 \
        case 0xFD:                                                                                 \
        case 0xFF:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0xF8:                                                                                 \
        case 0xF9:                                                                                 \
        case 0xFB:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0xEE:                                                                                 \
        case 0xEF:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0xEC:                                                                                 \
        case 0xED:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0xEB:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xEA:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xE9:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xE8:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xE0:                                                                                 \
        case 0xE1:                                                                                 \
        case 0xE2:                                                                                 \
        case 0xE3:                                                                                 \
        case 0xE4:                                                                                 \
        case 0xE5:                                                                                 \
        case 0xE6:                                                                                 \
        case 0xE7:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(3);                                                                        \
            continue;                                                                              \
        case 0xDC:                                                                                 \
        case 0xDD:                                                                                 \
        case 0xDF:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0xD8:                                                                                 \
        case 0xD9:                                                                                 \
        case 0xDB:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0xCE:                                                                                 \
        case 0xCF:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0xCC:                                                                                 \
        case 0xCD:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0xCB:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xCA:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xC9:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xC8:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0xC0:                                                                                 \
        case 0xC1:                                                                                 \
        case 0xC2:                                                                                 \
        case 0xC3:                                                                                 \
        case 0xC4:                                                                                 \
        case 0xC5:                                                                                 \
        case 0xC6:                                                                                 \
        case 0xC7:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(3);                                                                        \
            continue;                                                                              \
        case 0x7E:                                                                                 \
        case 0x7F:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x7C:                                                                                 \
        case 0x7D:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x77:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x76:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x70:                                                                                 \
        case 0x71:                                                                                 \
        case 0x72:                                                                                 \
        case 0x73:                                                                                 \
        case 0x74:                                                                                 \
        case 0x75:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(4);                                                                        \
            continue;                                                                              \
        case 0x6E:                                                                                 \
        case 0x6F:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x6C:                                                                                 \
        case 0x6D:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x67:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x66:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x60:                                                                                 \
        case 0x61:                                                                                 \
        case 0x62:                                                                                 \
        case 0x63:                                                                                 \
        case 0x64:                                                                                 \
        case 0x65:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(4);                                                                        \
            continue;                                                                              \
        case 0x5F:                                                                                 \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x5E:                                                                                 \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x58:                                                                                 \
        case 0x59:                                                                                 \
        case 0x5A:                                                                                 \
        case 0x5B:                                                                                 \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            continue;                                                                              \
        case 0x57:                                                                                 \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x56:                                                                                 \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x50:                                                                                 \
        case 0x51:                                                                                 \
        case 0x52:                                                                                 \
        case 0x53:                                                                                 \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            continue;                                                                              \
        case 0x4F:                                                                                 \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x4E:                                                                                 \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x48:                                                                                 \
        case 0x49:                                                                                 \
        case 0x4A:                                                                                 \
        case 0x4B:                                                                                 \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            continue;                                                                              \
        case 0x47:                                                                                 \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x46:                                                                                 \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x40:                                                                                 \
        case 0x41:                                                                                 \
        case 0x42:                                                                                 \
        case 0x43:                                                                                 \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            continue;                                                                              \
        case 0x3C:                                                                                 \
        case 0x3D:                                                                                 \
        case 0x3F:                                                                                 \
            MPVABDEC_COEF(3, 1, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x38:                                                                                 \
        case 0x39:                                                                                 \
        case 0x3B:                                                                                 \
            MPVABDEC_COEF(3, 1, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x34:                                                                                 \
        case 0x35:                                                                                 \
        case 0x37:                                                                                 \
            MPVABDEC_COEF(4, 1, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x30:                                                                                 \
        case 0x31:                                                                                 \
        case 0x33:                                                                                 \
            MPVABDEC_COEF(4, 1, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x2C:                                                                                 \
        case 0x2D:                                                                                 \
        case 0x2F:                                                                                 \
            MPVABDEC_COEF(0, 3, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x28:                                                                                 \
        case 0x29:                                                                                 \
        case 0x2B:                                                                                 \
            MPVABDEC_COEF(0, 3, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            continue;                                                                              \
        case 0x20:                                                                                 \
        case 0x21:                                                                                 \
        case 0x22:                                                                                 \
        case 0x23:                                                                                 \
        case 0x24:                                                                                 \
        case 0x25:                                                                                 \
        case 0x26:                                                                                 \
        case 0x27:                                                                                 \
            code <<= 1;                                                                            \
            MPVABDEC_RL8(code >> 25);                                                              \
            MPVBIT_SKIP(prm->len);                                                                 \
            MPVABDEC_COEF_RL();                                                                    \
            continue;                                                                              \
        case 0x1E:                                                                                 \
        case 0x1F:                                                                                 \
            MPVABDEC_COEF(5, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x1C:                                                                                 \
        case 0x1D:                                                                                 \
            MPVABDEC_COEF(5, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x1A:                                                                                 \
        case 0x1B:                                                                                 \
            MPVABDEC_COEF(1, 2, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x18:                                                                                 \
        case 0x19:                                                                                 \
            MPVABDEC_COEF(1, 2, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x16:                                                                                 \
        case 0x17:                                                                                 \
            MPVABDEC_COEF(6, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x14:                                                                                 \
        case 0x15:                                                                                 \
            MPVABDEC_COEF(6, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x12:                                                                                 \
        case 0x13:                                                                                 \
            MPVABDEC_COEF(7, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x10:                                                                                 \
        case 0x11:                                                                                 \
            MPVABDEC_COEF(7, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            continue;                                                                              \
        case 0x0F:                                                                                 \
            MPVABDEC_COEF(8, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x0E:                                                                                 \
            MPVABDEC_COEF(8, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x0D:                                                                                 \
            MPVABDEC_COEF(0, 4, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x0C:                                                                                 \
            MPVABDEC_COEF(0, 4, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x0B:                                                                                 \
            MPVABDEC_COEF(9, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x0A:                                                                                 \
            MPVABDEC_COEF(9, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x09:                                                                                 \
            MPVABDEC_COEF(2, 2, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x08:                                                                                 \
            MPVABDEC_COEF(2, 2, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            continue;                                                                              \
        case 0x04:                                                                                 \
        case 0x05:                                                                                 \
        case 0x06:                                                                                 \
        case 0x07:                                                                                 \
            code <<= 1;                                                                            \
            MPVABDEC_ESCAPE();                                                                     \
            MPVABDEC_COEF_RL();                                                                    \
            MPVBIT_SKIP(prm->len);                                                                 \
            continue;                                                                              \
        case 0x02:                                                                                 \
        case 0x03:                                                                                 \
            bits = (code >> 21) & 0x3FF;                                                           \
            prm->len = 11;                                                                         \
            rl = mpv->rl_4[bits >> 1];                                                             \
            MPVABDEC_RL(bits);                                                                     \
            MPVBIT_SKIP(prm->len);                                                                 \
            MPVABDEC_COEF_RL();                                                                    \
            continue;                                                                              \
        case 0x01:                                                                                 \
            bits = (code >> 19) & 0xFFF;                                                           \
            prm->len = 13;                                                                         \
            rl = mpv->rl_2[bits >> 1];                                                             \
            MPVABDEC_RL(bits);                                                                     \
            MPVBIT_SKIP(prm->len);                                                                 \
            MPVABDEC_COEF_RL();                                                                    \
            continue;                                                                              \
        case 0x00:                                                                                 \
            code <<= 1;                                                                            \
            if ((code >> 24) != 0) {                                                               \
                code >>= 19;                                                                       \
                prm->len = 14;                                                                     \
                rl = mpv->rl_1[code >> 1];                                                         \
            } else {                                                                               \
                MPVABDEC_RL0();                                                                    \
            }                                                                                      \
            MPVABDEC_RL(code);                                                                     \
            MPVBIT_SKIP(prm->len);                                                                 \
            MPVABDEC_COEF_RL();                                                                    \
            continue;                                                                              \
        case 0xFE:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0xFA:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0xF0:                                                                                 \
        case 0xF1:                                                                                 \
        case 0xF2:                                                                                 \
        case 0xF3:                                                                                 \
        case 0xF4:                                                                                 \
        case 0xF5:                                                                                 \
        case 0xF6:                                                                                 \
        case 0xF7:                                                                                 \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            break;                                                                                 \
        case 0xDE:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0xDA:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0xD0:                                                                                 \
        case 0xD1:                                                                                 \
        case 0xD2:                                                                                 \
        case 0xD3:                                                                                 \
        case 0xD4:                                                                                 \
        case 0xD5:                                                                                 \
        case 0xD6:                                                                                 \
        case 0xD7:                                                                                 \
            MPVABDEC_COEF(0, 1, 0);                                                                \
            MPVBIT_SKIP(5);                                                                        \
            break;                                                                                 \
        case 0x80:                                                                                 \
        case 0x81:                                                                                 \
        case 0x82:                                                                                 \
        case 0x83:                                                                                 \
        case 0x84:                                                                                 \
        case 0x85:                                                                                 \
        case 0x86:                                                                                 \
        case 0x87:                                                                                 \
        case 0x88:                                                                                 \
        case 0x89:                                                                                 \
        case 0x8A:                                                                                 \
        case 0x8B:                                                                                 \
        case 0x8C:                                                                                 \
        case 0x8D:                                                                                 \
        case 0x8E:                                                                                 \
        case 0x8F:                                                                                 \
        case 0x90:                                                                                 \
        case 0x91:                                                                                 \
        case 0x92:                                                                                 \
        case 0x93:                                                                                 \
        case 0x94:                                                                                 \
        case 0x95:                                                                                 \
        case 0x96:                                                                                 \
        case 0x97:                                                                                 \
        case 0x98:                                                                                 \
        case 0x99:                                                                                 \
        case 0x9A:                                                                                 \
        case 0x9B:                                                                                 \
        case 0x9C:                                                                                 \
        case 0x9D:                                                                                 \
        case 0x9E:                                                                                 \
        case 0x9F:                                                                                 \
        case 0xA0:                                                                                 \
        case 0xA1:                                                                                 \
        case 0xA2:                                                                                 \
        case 0xA3:                                                                                 \
        case 0xA4:                                                                                 \
        case 0xA5:                                                                                 \
        case 0xA6:                                                                                 \
        case 0xA7:                                                                                 \
        case 0xA8:                                                                                 \
        case 0xA9:                                                                                 \
        case 0xAA:                                                                                 \
        case 0xAB:                                                                                 \
        case 0xAC:                                                                                 \
        case 0xAD:                                                                                 \
        case 0xAE:                                                                                 \
        case 0xAF:                                                                                 \
        case 0xB0:                                                                                 \
        case 0xB1:                                                                                 \
        case 0xB2:                                                                                 \
        case 0xB3:                                                                                 \
        case 0xB4:                                                                                 \
        case 0xB5:                                                                                 \
        case 0xB6:                                                                                 \
        case 0xB7:                                                                                 \
        case 0xB8:                                                                                 \
        case 0xB9:                                                                                 \
        case 0xBA:                                                                                 \
        case 0xBB:                                                                                 \
        case 0xBC:                                                                                 \
        case 0xBD:                                                                                 \
        case 0xBE:                                                                                 \
        case 0xBF:                                                                                 \
            MPVBIT_SKIP(2);                                                                        \
            break;                                                                                 \
        case 0x78:                                                                                 \
        case 0x79:                                                                                 \
        case 0x7A:                                                                                 \
        case 0x7B:                                                                                 \
            MPVABDEC_COEF(1, 1, 1);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            break;                                                                                 \
        case 0x68:                                                                                 \
        case 0x69:                                                                                 \
        case 0x6A:                                                                                 \
        case 0x6B:                                                                                 \
            MPVABDEC_COEF(1, 1, 0);                                                                \
            MPVBIT_SKIP(6);                                                                        \
            break;                                                                                 \
        case 0x5C:                                                                                 \
        case 0x5D:                                                                                 \
            MPVABDEC_COEF(2, 1, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            break;                                                                                 \
        case 0x54:                                                                                 \
        case 0x55:                                                                                 \
            MPVABDEC_COEF(2, 1, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            break;                                                                                 \
        case 0x4C:                                                                                 \
        case 0x4D:                                                                                 \
            MPVABDEC_COEF(0, 2, 1);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            break;                                                                                 \
        case 0x44:                                                                                 \
        case 0x45:                                                                                 \
            MPVABDEC_COEF(0, 2, 0);                                                                \
            MPVBIT_SKIP(7);                                                                        \
            break;                                                                                 \
        case 0x3E:                                                                                 \
            MPVABDEC_COEF(3, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0x3A:                                                                                 \
            MPVABDEC_COEF(3, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0x36:                                                                                 \
            MPVABDEC_COEF(4, 1, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0x32:                                                                                 \
            MPVABDEC_COEF(4, 1, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0x2E:                                                                                 \
            MPVABDEC_COEF(0, 3, 1);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        case 0x2A:                                                                                 \
            MPVABDEC_COEF(0, 3, 0);                                                                \
            MPVBIT_SKIP(8);                                                                        \
            break;                                                                                 \
        }                                                                                          \
        break;                                                                                     \
    }

/* the result: the place of the last coefficient, negative when there are others in front of it */
#define MPVABDEC_RESULT()                                                                          \
    do {                                                                                           \
        val = prm->idx;                                                                            \
        if (val != prm->idx0) {                                                                    \
            val = -val;                                                                            \
        }                                                                                          \
        prm->idx = val;                                                                            \
    } while (0)

/* intra blocks */
#define MPVABDEC_LEVEL(level) ((level) * 2)

/* The DC value of this block has 11 bits. The next 10 bits give the size of the difference to the
 * predicted value. */
Sint32 MPVABDEC_IntraBlockDc11(MPV_OBJ *mpv, MPV_BLKPRM *prm) {
    Uint32 bbuf;
    Uint32 nbuf;
    Sint32 bitpos;
    Uint32 *ptr;
    const Sint8 *zz;
    Uint32 code;
    Uint32 bits;
    Uint32 rl;
    Sint32 level;
    Sint32 lv;
    Sint32 val;
    Sint32 coef;
    Uint32 dcsiz;
    Uint32 len;
    Sint32 dc;

    MPVBIT_LOAD(mpv);
    MPVBIT_PEEK32(code);
    dcsiz = (Uint8)prm->dctbl[code >> 22];
    dc = dcsiz >> 4;
    len = dcsiz & 0xF;
    if (dc != 0) {
        /* a difference of n bits; when the first is a 0, it is 2^n - 1 less */
        code <<= len;
        len += dc;
        code = (Sint32)code >> 1;
        code ^= 0x80000000;
        dc = ((Sint32)code >> (31 - dc)) + (code >> 31);
    }
    MPVBIT_SKIP(len);
    dc += *prm->dcpred;
    *prm->dcpred = dc;
    prm->dst[0] = 0.125f * (Float32)dc;
    prm->idx0 = 0;
    prm->idx = 0;
    zz = mpv->zigzag_tbl;
    MPVABDEC_AC_LOOP();
    MPVBIT_SAVE(mpv);
    MPVABDEC_RESULT();
    return prm->idx;
}

/* The DC value has 8 bits, as in MPEG-1, and the next 7 bits give the size of the difference. The
 * blocks of a D picture have no other coefficients. */
Sint32 MPVABDEC_IntraBlock(MPV_OBJ *mpv, MPV_BLKPRM *prm) {
    Uint32 bbuf;
    Uint32 nbuf;
    Sint32 bitpos;
    Uint32 *ptr;
    const Sint8 *zz;
    Uint32 code;
    Uint32 bits;
    Uint32 rl;
    Sint32 level;
    Sint32 lv;
    Sint32 val;
    Sint32 coef;
    Uint32 dccode;
    Uint32 dcsiz;
    Uint32 len;
    Sint32 dc;
    Uint32 sbit;

    MPVBIT_LOAD(mpv);
    MPVBIT_PEEK(dccode, 16);
    dcsiz = (Uint8)prm->dctbl[dccode >> 9];
    dc = dcsiz >> 4;
    len = dcsiz & 0xF;
    if (dc != 0) {
        /* as above */
        dccode &= mpv->bitmsk_tbl[len];
        len += dc;
        dccode >>= 16 - len;
        sbit = 1 << (dc - 1);
        if ((dccode & sbit) == 0) {
            dccode += 1 - sbit * 2;
        }
        dc = dccode * 8;
    }
    MPVBIT_SKIP(len);
    dc += *prm->dcpred;
    *prm->dcpred = dc;
    prm->dst[0] = 0.125f * (Float32)dc;
    prm->idx0 = 0;
    prm->idx = 0;
    zz = mpv->zigzag_tbl;
    if (mpv->picatr.pic_type != MPV_PTYPE_D) {
        MPVABDEC_AC_LOOP();
    }
    MPVBIT_SAVE(mpv);
    MPVABDEC_RESULT();
    return prm->idx;
}

/* other blocks: half a step more, away from 0 */
#undef MPVABDEC_LEVEL
#define MPVABDEC_LEVEL(level) ((level) * 2 + 1)

Sint32 MPVABDEC_NintraBlock(MPV_OBJ *mpv, MPV_BLKPRM *prm) {
    Float64 *blk = (Float64 *)prm->dst;
    const Sint8 *zz;
    Uint32 bbuf;
    Uint32 nbuf;
    Sint32 bitpos;
    Uint32 *ptr;
    Uint32 code;
    Uint32 bits;
    Uint32 rl;
    Sint32 level;
    Sint32 lv;
    Sint32 val;
    Sint32 coef;

    MPV_CLR_BLK(blk);
    MPVBIT_LOAD(mpv);
    MPVBIT_PEEK32(code);
    if ((Sint32)code < 0) {
        /* The block has at least one coefficient. So this is not its end (10), but 1 or -1. */
        prm->sign = (code >> 30) & 1;
        prm->level = 1;
        prm->run = 0;
        prm->len = 2;
    } else {
        code <<= 1;
        bits = code >> 24;
        switch (bits) {
        default:
            MPVABDEC_RL8(bits >> 1);
            goto skip;
        case 4:
        case 5:
        case 6:
        case 7:
            code >>= 22;
            prm->len = 11;
            rl = mpv->rl_4[code >> 1];
            break;
        case 2:
        case 3:
            code >>= 20;
            prm->len = 13;
            rl = mpv->rl_2[code >> 1];
            break;
        case 1:
            code >>= 19;
            prm->len = 14;
            rl = mpv->rl_1[code >> 1];
            break;
        case 0:
            MPVABDEC_RL0();
            break;
        }
        MPVABDEC_RL(code);
    }
skip:
    MPVBIT_SKIP(prm->len);
    zz = mpv->zigzag_tbl + prm->run;
    prm->idx = prm->idx0 = *zz;
    MPVABDEC_STORE_RL();
    MPVABDEC_AC_LOOP();
    MPVBIT_SAVE(mpv);
    MPVABDEC_RESULT();
    return prm->idx;
}
