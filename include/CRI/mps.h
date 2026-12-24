#ifndef CRI_MPS_H
#define CRI_MPS_H

/* CRI MPS (mps_*.c): the decoder for MPEG-1 system streams. */

#include "CRI/cri_xpt.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MPS_OBJ *MPS;

/* The records below live in the work buffer passed to MPS_Init. SFD passes sfmps_libwork, which
 * the original link places at a 4-mod-8 address (every region), so 8-byte alignment of their
 * 64-bit fields is not guaranteed at run time. */

/* pack header (16 bytes, holds the 64-bit SCR) */
typedef struct {
    Sint64 scr;   /* 0x00 */
    Sint32 mpeg1; /* 0x08 TRUE when the header is one of MPEG-1; nothing reads it (name inferred) */
    Sint32 mux_rate; /* 0x0C 22-bit pack-header mux rate in 50-byte/s units (-1: none seen) */
} MPS_PACKHD;
CHECK_SIZEOF(MPS_PACKHD, 0x10);

/* System header. The members have the names of the syntax elements; -1 when none was seen. */
typedef struct {
    Sint32 header_length;          /* 0x00 */
    Sint32 rate_bound;             /* 0x04 in units of 50 bytes/s */
    Sint32 audio_bound;            /* 0x08 most sound streams at a time */
    Sint32 video_bound;            /* 0x0C most video streams at a time */
    Sint32 fixed_flag;             /* 0x10 the rate is constant */
    Sint32 CSPS_flag;              /* 0x14 */
    Sint32 system_audio_lock_flag; /* 0x18 */
    Sint32 system_video_lock_flag; /* 0x1C */
} MPS_SYSHD;
CHECK_SIZEOF(MPS_SYSHD, 0x20);

/* packet header (names of the members inferred, most of them from the syntax elements) */
typedef struct {
    Sint64 pts;             /* 0x00 */
    Sint64 dts;             /* 0x08 */
    Sint32 stream_id;       /* 0x10 */
    Sint32 type;            /* 0x14 MPS_PKT_* */
    Sint32 idx;             /* 0x18 number of the stream among those of its type */
    Sint32 packet_length;   /* 0x1C bytes behind the length field */
    Sint32 STD_buffer_size; /* 0x20 in bytes */
    Sint32 datalen;         /* 0x24 bytes of data behind the header */
} MPS_PKETHD;
CHECK_SIZEOF(MPS_PKETHD, 0x28);

/* What the callback for system headers gets. The names of the records and of the callbacks' types
 * are inferred, the members have those of the syntax elements. */
typedef struct {
    Uint8 stream_id;              /* 0x00 */
    Uint8 STD_buffer_bound_scale; /* 0x01 */
    Uint16 STD_buffer_size_bound; /* 0x02 */
} MPS_STMINF;
CHECK_SIZEOF(MPS_STMINF, 0x4);

typedef struct {
    Sint32 rate_bound;                  /* 0x00 */
    Uint8 audio_bound;                  /* 0x04 */
    Uint8 fixed_flag;                   /* 0x05 */
    Uint8 CSPS_flag;                    /* 0x06 */
    Uint8 system_audio_lock_flag;       /* 0x07 */
    Uint8 system_video_lock_flag;       /* 0x08 */
    Uint8 video_bound;                  /* 0x09 */
    Uint8 packet_rate_restriction_flag; /* 0x0A in MPEG-2, reserved in MPEG-1 */
    Uint8 reserved;                     /* 0x0B */
    Sint32 nstm;                        /* 0x0C */
    MPS_STMINF stm[48];                 /* 0x10 */
} MPS_SYSHDINF;
CHECK_SIZEOF(MPS_SYSHDINF, 0xD0);

typedef void (*MPS_SYSTEMFN)(void *obj, MPS_SYSHDINF *inf);
typedef void (*MPS_PESFN)(void *obj, Uint8 stmid);

/* The error callback and the last error, of the library or of a handle (type name inferred). */
typedef struct {
    void (*func)(void *obj, Sint32 code); /* 0x00 */
    void *obj;                            /* 0x04 */
    Sint32 code;                          /* 0x08 */
} MPS_ERRINF;
CHECK_SIZEOF(MPS_ERRINF, 0xC);

/* MPS_OBJ.used */
#define MPS_HN_FREE 1
#define MPS_HN_USED 2

typedef struct MPS_OBJ {
    Sint32 used;          /* 0x00 */
    MPS_ERRINF errinf;    /* 0x04 */
    Sint32 pketlen_field; /* 0x10 bytes of a packet's length field: 2, otherwise 4 */
    Sint32 x14;           /* 0x14 */
    MPS_PACKHD packhd;    /* 0x18 */
    MPS_SYSHD last_syshd; /* 0x28 */
    MPS_SYSHD syshd[3];   /* 0x48 */
    MPS_PKETHD pkethd;    /* 0xA8 */
    Sint32 xd0;           /* 0xD0 */
    /* 0xD4 header decoder (MPSDEC_DecHdMpeg1) */
    Sint32 (*dechd_func)(struct MPS_OBJ *mps, Uint8 *adr, Sint32 len, Sint32 *used, Sint32 *flags);
    Sint32 xd8;         /* 0xD8 */
    Sint32 xdc;         /* 0xDC */
    Sint32 xe0;         /* 0xE0 */
    MPS_SYSTEMFN sysfn; /* 0xE4 system header callback (MPS_SetSystemFn) */
    void *sysobj;       /* 0xE8 */
    void *psmapfn;      /* 0xEC (MPS_SetPsMapFn) */
    void *psmapobj;     /* 0xF0 */
    MPS_PESFN pesfn;    /* 0xF4 packet header callback (MPS_SetPesFn) */
    void *pesobj;       /* 0xF8 */
    Sint32 xfc;         /* 0xFC */
} MPS_OBJ;
CHECK_SIZEOF(MPS_OBJ, 0x100);

/* MPS_PKETHD.type, from the stream id */
#define MPS_PKT_AUDIO 0   /* 0xC0 to 0xDF */
#define MPS_PKT_VIDEO 1   /* 0xE0 to 0xEF */
#define MPS_PKT_PRIVATE 2 /* 0xBD (private stream 1) and 0xBF (2) */
#define MPS_PKT_PADDING 3 /* 0xBE */
#define MPS_PKT_OTHER 4

/* Start codes as MPS_CheckDelim classifies them. They are unsigned, but its result is signed: the
 * original compares it with 0 as a signed number and with these as an unsigned one. */
#define MPS_DELIM_PACK 0x10000u
#define MPS_DELIM_SYSHD 0x20000u
#define MPS_DELIM_PKET 0x40000u
#define MPS_DELIM_END 0x80000u

/* library work (mps_lib.c): header + num_hn handles */
typedef struct {
    MPS_ERRINF errinf; /* 0x00 */
    Sint32 num_hn;     /* 0x0C */
    MPS_OBJ hn[1];     /* 0x10 */
} MPSLIB_WORK;
CHECK_SIZEOF(MPSLIB_WORK, 0x110);

extern MPSLIB_WORK *MPSLIB_libwork;

/* mps_lib.c */
const Char8 *MPS_GetVersionStr(void);
Sint32 MPS_Init(Sint32 num_hn, void *work);
void MPS_Finish(void);
void MPSLIB_InitErrInf(MPS_ERRINF *errinf);
Sint32 MPSLIB_SetErr(MPS mps, Sint32 code);
Sint32 MPS_SetErrFn(MPS mps, void (*func)(void *obj, Sint32 code), void *obj);
Sint32 MPSLIB_CheckHn(MPS mps);
MPS MPS_Create(void);
Sint32 MPS_Destroy(MPS mps);

/* mps_del.c */
Sint32 MPS_CheckDelim(Uint8 *p);

/* mps_dec.c */
Sint32 MPSDEC_DecHdMpeg1(MPS mps, Uint8 *adr, Sint32 len, Sint32 *used, Sint32 *flags);
Sint32 MPS_DecHd(MPS mps, Uint8 *adr, Sint32 len, Sint32 *used, Sint32 *flags);
void MPS_SetPesFn(MPS mps, MPS_PESFN fn, void *obj);
void MPS_SetPsMapFn(MPS mps, void *fn, void *obj);
void MPS_SetSystemFn(MPS mps, MPS_SYSTEMFN fn, void *obj);
void MPSDEC_Finish(void);
void MPSDEC_Init(void);

/* mps_get.c */
Sint32 MPS_GetPketHd(MPS mps, MPS_PKETHD *hd);
Sint32 MPS_GetLastSysHd(MPS mps, MPS_SYSHD *hd);
Sint32 MPS_GetSysHd(MPS mps, MPS_SYSHD *hd, Sint32 no);
Sint32 MPS_GetPackHd(MPS mps, MPS_PACKHD *hd);
void MPSGET_Finish(void);
void MPSGET_Init(void);

#ifdef __cplusplus
}
#endif

#endif
