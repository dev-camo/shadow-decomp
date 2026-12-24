/* CRI MPS (mps_dec.c): decodes the headers of an MPEG-1 system stream: the pack header (clock
 * reference and rate), the system header, which it hands to a callback, and the packet header
 * (stream, time stamps and length). The driver for the system stream (sfd_mps.c) calls
 * MPS_DecHd. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/mps.h"
#include "CRI/mpv_bit.h"
#include "layout_check.h"

/* Reads n bits without going on. Matching workaround: a macro for the last field of the pack header
 * only. The original works out how many bits come from the next word twice; with MPVBIT_GET, whose
 * other results nothing uses there, it does so once (3 words). Revisit when one macro gives all
 * reads. */
#define MPSDEC_GET_LAST(val, n)                                                                    \
    do {                                                                                           \
        if (bitpos >= 32 - (n)) {                                                                  \
            if (bitpos - (32 - (n)) != 0) {                                                        \
                bbuf |= nbuf >> ((n) - (bitpos - (32 - (n))));                                     \
                val = bbuf >> (32 - (n));                                                          \
            } else {                                                                               \
                val = bbuf >> (32 - (n));                                                          \
            }                                                                                      \
        } else {                                                                                   \
            val = bbuf >> (32 - (n));                                                              \
        }                                                                                          \
    } while (0)

/* A time stamp has 3, 15 and 15 bits, with a marker bit behind each part. */
#define MPSDEC_TIMESTAMP(hi, mid, lo) (((Sint64)(hi) << 30) | ((Sint64)(mid) << 15) | (Sint64)(lo))

static Sint32 mpsdec_DecOneHd(MPS mps, Uint8 *adr, Sint32 len, Sint32 *hdrlen, Sint32 *delim);
static void mpsdec_DecPackHd(MPS mps, Uint8 *adr, Sint32 *hdrlen);
static void mpsdec_DecSysHd(MPS mps, Uint8 *adr, Sint32 *hdrlen);
static void mpsdec_DecPketHd(MPS mps, Uint8 *adr, Sint32 *hdrlen, Sint32 pketlen_field);

/* Nothing to initialise. */
void MPSDEC_Init(void) {}

/* Nothing to release. */
void MPSDEC_Finish(void) {}

/* Sets the callback for system headers. The SFD driver passes the user's (SFD_COND_SYSFN and
 * SFD_COND_SYSOBJ). */
void MPS_SetSystemFn(MPS mps, MPS_SYSTEMFN fn, void *obj) {
    if (MPSLIB_CheckHn(mps) == 0) {
        mps->sysfn = fn;
        mps->sysobj = obj;
    }
}

/* Installs the program stream map callback; unused. */
void MPS_SetPsMapFn(MPS mps, void *fn, void *obj) {
    if (MPSLIB_CheckHn(mps) == 0) {
        mps->psmapfn = fn;
        mps->psmapobj = obj;
    }
}

/* Installs the PES (packet header) callback; unused by the Sofdec driver. */
void MPS_SetPesFn(MPS mps, MPS_PESFN fn, void *obj) {
    if (MPSLIB_CheckHn(mps) == 0) {
        mps->pesfn = fn;
        mps->pesobj = obj;
    }
}

/* Decodes the pack / system / packet header at `adr` through the handle's header decoder
 * (MPSDEC_DecHdMpeg1): *used = header bytes consumed, *flags = what was found; the payload follows.
 * Error 0xFF020301 for a bad handle. */
Sint32 MPS_DecHd(MPS mps, Uint8 *adr, Sint32 len, Sint32 *used, Sint32 *flags) {
    *used = 0;
    *flags = 0;
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020301);
    }
    return mps->dechd_func(mps, adr, len, used, flags);
}

/* Decodes the headers at the start of the data, up to and including the first packet header. *used
 * and *flags grow by the bytes and the start codes that were read. The last system header is kept a
 * second time for its kind: with audio streams, with video streams, or with neither. */
Sint32 MPSDEC_DecHdMpeg1(MPS mps, Uint8 *adr, Sint32 len, Sint32 *used, Sint32 *flags) {
    Sint32 hdrlen;
    Sint32 delim;
    Sint32 cont;
    Sint32 idx;

    while (len >= 4) {
        cont = mpsdec_DecOneHd(mps, adr, len, &hdrlen, &delim);
        *flags |= delim;
        adr += hdrlen;
        len -= hdrlen;
        *used += hdrlen;
        if (cont == 0) {
            break;
        }
    }
    if (*flags & MPS_DELIM_SYSHD) {
        if (mps->last_syshd.audio_bound != 0) {
            idx = 0;
        } else if (mps->last_syshd.video_bound != 0) {
            idx = 1;
        } else {
            idx = 2;
        }
        mps->syshd[idx] = mps->last_syshd;
    }
    return 0;
}

/* Decodes one header and returns 1 when another one can follow, that is, after a pack or system
 * header. (PS2 0x1937D0) */
static Sint32 mpsdec_DecOneHd(MPS mps, Uint8 *adr, Sint32 len, Sint32 *hdrlen, Sint32 *delim) {
    Sint32 cont;

    *hdrlen = 0;
    cont = 0;
    *delim = MPS_CheckDelim(adr);
    switch (*delim) {
    case MPS_DELIM_PACK:
        mpsdec_DecPackHd(mps, adr, hdrlen);
        cont = 1;
        break;
    case MPS_DELIM_SYSHD:
        mpsdec_DecSysHd(mps, adr, hdrlen);
        cont = 1;
        break;
    case MPS_DELIM_PKET:
        mpsdec_DecPketHd(mps, adr, hdrlen, mps->pketlen_field);
        if (mps->pesfn != NULL) {
            mps->pesfn(mps->pesobj, (Uint8)mps->pkethd.stream_id);
        }
        break;
    case MPS_DELIM_END:
        break;
    default:
        break;
    }
    return cont;
}

/* pack header: adr points at the 00 00 01 BA start code; MPEG-1 packs are 12 bytes */
static void mpsdec_DecPackHd(MPS mps, Uint8 *adr, Sint32 *hdrlen) {
    MPS_PACKHD *hd;
    Uint32 *ptr;
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 nbuf;
    Uint32 ver;
    Uint32 hi;
    Uint32 mid;
    Uint32 lo;
    Uint32 rate;

    hd = &mps->packhd;
    MPVBIT_INIT(adr + 4);
    MPVBIT_GET2(ver);
    MPVBIT_SKIP(2);
    MPVBIT_GET(hi, 3);
    MPVBIT_SKIP(1);
    MPVBIT_GET(mid, 15);
    MPVBIT_SKIP(1);
    MPVBIT_GET(lo, 15);
    MPVBIT_SKIP(1);
    MPVBIT_SKIP(1);
    MPSDEC_GET_LAST(rate, 22);
    hd->scr = MPSDEC_TIMESTAMP(hi, mid, lo);
    hd->mpeg1 = ver == 0;
    hd->mux_rate = rate;
    *hdrlen = 12;
}

/* system header: adr points at the 00 00 01 BB start code */
static void mpsdec_DecSysHd(MPS mps, Uint8 *adr, Sint32 *hdrlen) {
    MPS_SYSHD *hd;
    MPS_SYSHDINF inf;
    Uint32 bbuf;
    Sint32 bitpos;
    Uint32 nbuf;
    Uint32 *ptr;
    Uint32 v;
    Uint32 rsv;
    Uint32 id;
    Uint32 scale;
    Uint32 bound;
    Uint8 *end;

    hd = &mps->last_syshd;
    MPVBIT_INIT(adr + 4);
    MPVBIT_GET(hd->header_length, 16);
    MPVBIT_SKIP(1);
    MPVBIT_GET(hd->rate_bound, 22);
    MPVBIT_SKIP(1);
    MPVBIT_GET(hd->audio_bound, 6);
    MPVBIT_GET1(hd->fixed_flag);
    MPVBIT_GET1(hd->CSPS_flag);
    MPVBIT_GET1(hd->system_audio_lock_flag);
    MPVBIT_GET1(hd->system_video_lock_flag);
    MPVBIT_SKIP(1);
    MPVBIT_GET(hd->video_bound, 5);
    MPVBIT_GET(rsv, 8);
    inf.nstm = 0;
    for (;;) {
        MPVBIT_PEEK1(v);
        if (v == 0) {
            break;
        }
        MPVBIT_GET(id, 8);
        MPVBIT_SKIP(2);
        MPVBIT_GET1(scale);
        MPVBIT_GET(bound, 13);
        inf.stm[inf.nstm].stream_id = id;
        inf.stm[inf.nstm].STD_buffer_bound_scale = scale;
        inf.stm[inf.nstm].STD_buffer_size_bound = bound;
        inf.nstm++;
    }
    end = (Uint8 *)(ptr - 2) + ((bitpos + 7) >> 3);
    *hdrlen = end - adr;
    if (MPS_CheckDelim(end) == 0 && MPS_CheckDelim(end + 1) == MPS_DELIM_PKET) {
        (*hdrlen)++;
    }
    if (mps->sysfn != NULL) {
        inf.rate_bound = hd->rate_bound;
        inf.audio_bound = hd->audio_bound;
        inf.fixed_flag = hd->fixed_flag;
        inf.CSPS_flag = hd->CSPS_flag;
        inf.system_audio_lock_flag = hd->system_audio_lock_flag;
        inf.system_video_lock_flag = hd->system_video_lock_flag;
        inf.video_bound = hd->video_bound;
        inf.packet_rate_restriction_flag = (rsv >> 7) & 1;
        inf.reserved = rsv & 0x7F;
        mps->sysfn(mps->sysobj, &inf);
    }
}

/* packet header: adr points at the 00 00 01 start code, hdrlen receives the header length */
static void mpsdec_DecPketHd(MPS mps, Uint8 *adr, Sint32 *hdrlen, Sint32 pketlen_field) {
    MPS_PKETHD *hd;
    Uint32 bbuf;
    Sint32 bitpos;
    Uint32 nbuf;
    Uint32 *ptr;
    Sint32 stmid;
    Sint32 type;
    Sint32 idx;
    Uint32 v;
    Sint32 scale;
    Uint32 size;
    Uint32 hi;
    Uint32 mid;
    Uint32 lo;
    Sint32 len;
    Uint8 *end;

    hd = &mps->pkethd;
    MPVBIT_INIT(adr + 3);
    MPVBIT_GET(stmid, 8);
    hd->stream_id = stmid;
    if (stmid >= 0xE0 && stmid <= 0xEF) {
        type = MPS_PKT_VIDEO;
        idx = stmid - 0xE0;
    } else if (stmid >= 0xC0 && stmid <= 0xDF) {
        type = MPS_PKT_AUDIO;
        idx = stmid - 0xC0;
    } else if (stmid == 0xBD) {
        type = MPS_PKT_PRIVATE;
        idx = 1;
    } else if (stmid == 0xBF) {
        type = MPS_PKT_PRIVATE;
        idx = 2;
    } else if (stmid == 0xBE) {
        type = MPS_PKT_PADDING;
        idx = 0;
    } else {
        type = MPS_PKT_OTHER;
        idx = 0;
    }
    hd->type = type;
    hd->idx = idx;
    if (pketlen_field == 2) {
        MPVBIT_GET(hd->packet_length, 16);
        len = 6;
    } else {
        MPVBIT_GET32(hd->packet_length);
        len = 8;
    }
    if (stmid == 0xBF || stmid == 0xBE) {
        *hdrlen = len;
        hd->datalen = hd->packet_length;
        return;
    }
    for (;;) {
        MPVBIT_PEEK(v, 8);
        if (v != 0xFF) {
            break;
        }
        MPVBIT_SKIP(8);
    }
    MPVBIT_PEEK(v, 2);
    if (v == 1) {
        MPVBIT_SKIP(2);
        MPVBIT_GET1(scale);
        MPVBIT_GET(size, 13);
        size <<= 7;
        if (scale) {
            size <<= 3;
        }
        hd->STD_buffer_size = size;
    }
    MPVBIT_PEEK(v, 4);
    if (v == 2) {
        MPVBIT_SKIP(4);
        MPVBIT_GET(hi, 3);
        MPVBIT_SKIP(1);
        MPVBIT_GET(mid, 15);
        MPVBIT_SKIP(1);
        MPVBIT_GET(lo, 15);
        MPVBIT_SKIP(1);
        hd->pts = MPSDEC_TIMESTAMP(hi, mid, lo);
        hd->dts = -1;
    } else if (v == 3) {
        MPVBIT_SKIP(4);
        MPVBIT_GET(hi, 3);
        MPVBIT_SKIP(1);
        MPVBIT_GET(mid, 15);
        MPVBIT_SKIP(1);
        MPVBIT_GET(lo, 15);
        MPVBIT_SKIP(1);
        hd->pts = MPSDEC_TIMESTAMP(hi, mid, lo);
        MPVBIT_SKIP(4);
        MPVBIT_GET(hi, 3);
        MPVBIT_SKIP(1);
        MPVBIT_GET(mid, 15);
        MPVBIT_SKIP(1);
        MPVBIT_GET(lo, 15);
        MPVBIT_SKIP(1);
        hd->dts = MPSDEC_TIMESTAMP(hi, mid, lo);
    } else {
        MPVBIT_SKIP(8);
        hd->pts = -1;
        hd->dts = -1;
    }
    end = (Uint8 *)(ptr - 2) + ((bitpos + 7) >> 3);
    *hdrlen = end - adr;
    hd->datalen = hd->packet_length + len - *hdrlen;
}
