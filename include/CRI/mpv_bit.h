#ifndef CRI_MPV_BIT_H
#define CRI_MPV_BIT_H

#include "CRI/cri_xpt.h"

/* The bit reader of the video decoder (mpv_emp.c, mpv_dec.c, mpv_hdec.c, mpvabdec.c) and of the
 * decoder for the system stream (mps_dec.c). It keeps its state in locals of the function: `bbuf`
 * has the current 32 bits, `bitpos` says how many of them are used, `nbuf` has the next 32 bits,
 * and `ptr` points behind them. */

#define MPVBIT_INIT(buf)                                                                           \
    do {                                                                                           \
        ptr = (Uint32 *)((Uint32)(buf) & ~3);                                                      \
        bitpos = ((Uint32)(buf) - (Uint32)ptr) << 3;                                               \
        bbuf = *ptr++;                                                                             \
        bbuf <<= bitpos;                                                                           \
        nbuf = *ptr++;                                                                             \
    } while (0)

#define MPVBIT_PEEK(val, n)                                                                        \
    do {                                                                                           \
        val = bbuf >> (32 - (n));                                                                  \
        if (bitpos > 32 - (n)) {                                                                   \
            val |= nbuf >> (64 - (n) - bitpos);                                                    \
        }                                                                                          \
    } while (0)

/* a single bit is always in the current word */
#define MPVBIT_PEEK1(val)                                                                          \
    do {                                                                                           \
        val = bbuf >> 31;                                                                          \
    } while (0)

#define MPVBIT_PEEK32(val)                                                                         \
    do {                                                                                           \
        val = bbuf;                                                                                \
        if (bitpos != 0) {                                                                         \
            val |= nbuf >> (32 - bitpos);                                                          \
        }                                                                                          \
    } while (0)

/* the first read consumes the whole 32-bit window */
#define MPVBIT_GET32(val)                                                                          \
    do {                                                                                           \
        if (bitpos != 0) {                                                                         \
            val = bbuf | (nbuf >> (32 - bitpos));                                                  \
            bbuf = nbuf << bitpos;                                                                 \
        } else {                                                                                   \
            val = bbuf;                                                                            \
            bbuf = nbuf;                                                                           \
        }                                                                                          \
        nbuf = *ptr++;                                                                             \
    } while (0)

#define MPVBIT_GET(val, n)                                                                         \
    do {                                                                                           \
        if (bitpos >= 32 - (n)) {                                                                  \
            bitpos -= 32 - (n);                                                                    \
            if (bitpos != 0) {                                                                     \
                bbuf |= nbuf >> ((n) - bitpos);                                                    \
                val = bbuf >> (32 - (n));                                                          \
                bbuf = nbuf << bitpos;                                                             \
            } else {                                                                               \
                val = bbuf >> (32 - (n));                                                          \
                bbuf = nbuf;                                                                       \
            }                                                                                      \
            nbuf = *ptr++;                                                                         \
        } else {                                                                                   \
            val = bbuf >> (32 - (n));                                                              \
            bitpos += (n);                                                                         \
            bbuf <<= (n);                                                                          \
        }                                                                                          \
    } while (0)

#define MPVBIT_SKIP(n)                                                                             \
    do {                                                                                           \
        bitpos += (n);                                                                             \
        if (bitpos >= 32) {                                                                        \
            bitpos -= 32;                                                                          \
            bbuf = nbuf << bitpos;                                                                 \
            nbuf = *ptr++;                                                                         \
        } else {                                                                                   \
            bbuf <<= (n);                                                                          \
        }                                                                                          \
    } while (0)

#define MPVBIT_GET1(val)                                                                           \
    do {                                                                                           \
        val = bbuf >> 31;                                                                          \
        if (bitpos == 31) {                                                                        \
            bbuf = nbuf;                                                                           \
            nbuf = *ptr++;                                                                         \
            bitpos = 0;                                                                            \
        } else {                                                                                   \
            bbuf <<= 1;                                                                            \
            bitpos++;                                                                              \
        }                                                                                          \
    } while (0)

/* When the two bits are in both words, one bit is in each. The PlayStation 2 release (SLUS-21261,
 * 0x1938D8) has these constants as well. */
#define MPVBIT_GET2(val)                                                                           \
    do {                                                                                           \
        if (bitpos >= 30) {                                                                        \
            bitpos -= 30;                                                                          \
            if (bitpos != 0) {                                                                     \
                bbuf |= nbuf >> 1;                                                                 \
                val = bbuf >> 30;                                                                  \
                bbuf = nbuf << 1;                                                                  \
            } else {                                                                               \
                val = bbuf >> 30;                                                                  \
                bbuf = nbuf;                                                                       \
            }                                                                                      \
            nbuf = *ptr++;                                                                         \
        } else {                                                                                   \
            val = bbuf >> 30;                                                                      \
            bbuf <<= 2;                                                                            \
            bitpos += 2;                                                                           \
        }                                                                                          \
    } while (0)

/* the state goes through the handle when another function reads on */
#define MPVBIT_SAVE(mpv)                                                                           \
    do {                                                                                           \
        (mpv)->bbuf = bbuf;                                                                        \
        (mpv)->nbuf = nbuf;                                                                        \
        (mpv)->bitpos = bitpos;                                                                    \
        (mpv)->bitptr = ptr;                                                                       \
    } while (0)

#define MPVBIT_LOAD(mpv)                                                                           \
    do {                                                                                           \
        bbuf = (mpv)->bbuf;                                                                        \
        nbuf = (mpv)->nbuf;                                                                        \
        bitpos = (mpv)->bitpos;                                                                    \
        ptr = (mpv)->bitptr;                                                                       \
    } while (0)

/* current byte position (rounded up to the next byte boundary) */
#define MPVBIT_BYTEPTR(q)                                                                          \
    do {                                                                                           \
        q = (Sint8 *)ptr;                                                                          \
        q += (bitpos + 7) >> 3;                                                                    \
        q -= 8;                                                                                    \
    } while (0)

#endif
