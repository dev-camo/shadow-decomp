#ifndef CRI_ADX_B_H
#define CRI_ADX_B_H

/* CRI ADXB, the basic decoder for sound files (adx_bsc.c and a file for each format), and ADXPD,
 * the expander that it uses for ADX data (adx_xpnd.c). Members named field_0xNN or padNN are
 * unknown. */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"
#include "layout_check.h"

/* WAVE files have the other byte order. The readers of AIFF and AU files read as if this were a
 * processor with that order and turn the bytes round afterwards. */
#define LE16(p) ((Uint16)(p)[0] | ((Uint16)(p)[1] << 8))
#define LE32(p)                                                                                    \
    ((Uint32)(p)[0] | ((Uint32)(p)[1] << 8) | ((Uint32)(p)[2] << 16) | ((Uint32)(p)[3] << 24))
#define SWAP16(x) ((((x) >> 8) & 0xFF) | (((x) & 0xFF) << 8))
#define SWAP32(x)                                                                                  \
    ((((x) >> 24) & 0xFF) | (((x) >> 8) & 0xFF00) | (((x) << 8) & 0xFF0000) | ((x) << 24))

/* Gives the decoder the place for its output: *wpos is the position in the output ring, *nroom the
 * number of samples that fit there, *lp_nsmpl the number of samples up to the end of the data. */
typedef void *(*ADXB_GETWR_FUNC)(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *lp_nsmpl);

/* Reports wlen bytes of input used and wnsmpl samples written. */
typedef void (*ADXB_ADDWR_FUNC)(void *obj, Sint32 wlen, Sint32 wnsmpl);

/* Gets the number of bytes of input used and of output written since the last call. */
typedef void (*ADXB_DECODE_FUNC)(void *obj, Sint32 innbyte, Sint32 outnbyte);

/* ADX_XPDOBJ.stat */
#define ADXPD_STAT_STOP 0
#define ADXPD_STAT_START 1
#define ADXPD_STAT_EXEC 2
#define ADXPD_STAT_DONE 3

/* A job of the expander. */
typedef struct _adx_xpnd_param {
    Sint32 nch;     /* 0x00 1 mono, 2 stereo */
    Sint8 *ibuf;    /* 0x04 input blocks */
    Sint32 nblk;    /* 0x08 number of input blocks */
    Sint16 *obuf_l; /* 0x0C */
    Sint16 *obuf_r; /* 0x10 */
} ADXPDPRM;
CHECK_SIZEOF(ADXPDPRM, 0x14);

typedef struct _adx_xpdobj {
    Sint32 used;      /* 0x00 */
    Sint32 xno;       /* 0x04 number of the handle */
    Sint32 mode;      /* 0x08 */
    Sint32 stat;      /* 0x0C ADXPD_STAT_* */
    Sint32 ndecblk;   /* 0x10 decoded blocks */
    ADXPDPRM xprm;    /* 0x14 */
    Sint16 dly[2][2]; /* 0x28 last two samples of each channel */
    Sint16 k[2];      /* 0x30 prediction coefficients */
    Sint16 key;       /* 0x34 running key of the scales */
    Sint16 km;        /* 0x36 its factor */
    Sint16 ka;        /* 0x38 its addend */
} ADX_XPDOBJ;
CHECK_SIZEOF(ADX_XPDOBJ, 0x3C);
typedef ADX_XPDOBJ *ADXPD;

/* ADX_BASIC.stat */
#define ADXB_STAT_STOP 0
#define ADXB_STAT_DECODE 1
#define ADXB_STAT_WRITE 2
#define ADXB_STAT_DONE 3

/* ADX_BASIC.fmttype, returned by ADXB_GetFormat */
#define ADXB_TYPE_ADX 0
#define ADXB_TYPE_WAV 1
#define ADXB_TYPE_SPSD 2
#define ADXB_TYPE_AIFF 3
#define ADXB_TYPE_AU 4
#define ADXB_TYPE_AHX 10

/* Input and output of the next step. */
typedef struct _adx_dec_para {
    Sint8 *ibuf;     /* 0x00 input blocks */
    Sint32 niblk;    /* 0x04 number of input blocks (PCM: samples) */
    Sint32 nch;      /* 0x08 */
    Sint32 blksize;  /* 0x0C bytes of a block */
    Sint32 blknsmpl; /* 0x10 samples of a block */
    Sint16 *pcmbuf;  /* 0x14 output ring */
    Sint32 pcmbsize; /* 0x18 its size in samples */
    Sint32 pcmbdist; /* 0x1C distance between the rings of the two channels */
    Sint32 wpos;     /* 0x20 from ADXB_GETWR_FUNC, as the two below */
    Sint32 nroom;    /* 0x24 */
    Sint32 lp_nsmpl; /* 0x28 */
} AdxDecPara;
CHECK_SIZEOF(AdxDecPara, 0x2C);

typedef struct _adx_intbuf {
    Sint16 used;               /* 0x00 */
    Sint16 hdcdflag;           /* 0x02 a header was decoded */
    Sint32 stat;               /* 0x04 ADXB_STAT_* */
    ADXPD xpd;                 /* 0x08 */
    Sint8 code;                /* 0x0C encoding in the header */
    Sint8 bps;                 /* 0x0D bits per sample */
    Sint8 nch;                 /* 0x0E */
    Sint8 blklen;              /* 0x0F bytes of a block */
    Sint32 blknsmpl;           /* 0x10 samples of a block */
    Sint32 sfreq;              /* 0x14 */
    Sint32 total_nsmpl;        /* 0x18 */
    Sint16 cof;                /* 0x1C cut-off frequency */
    Sint32 lp_ins_nsmpl;       /* 0x20 */
    Sint16 nloop;              /* 0x24 */
    Sint16 lp_type;            /* 0x26 */
    Sint32 lp_spos;            /* 0x28 loop start in samples */
    Sint32 lp_sofst;           /* 0x2C and in bytes */
    Sint32 lp_epos;            /* 0x30 loop end in samples */
    Sint32 lp_eofst;           /* 0x34 and in bytes */
    Sint32 maxnch;             /* 0x38 */
    Sint16 *pcmbuf;            /* 0x3C output ring */
    Sint32 pcmbsize;           /* 0x40 its size in samples */
    Sint32 pcmbdist;           /* 0x44 distance between two rings */
    AdxDecPara dp;             /* 0x48 */
    Sint32 ndecsmpl;           /* 0x74 */
    ADXB_GETWR_FUNC getwrfunc; /* 0x78 */
    void *getwrobj;            /* 0x7C */
    ADXB_ADDWR_FUNC addwrfunc; /* 0x80 */
    void *addwrobj;            /* 0x84 */
    Sint32 total_ndecsmpl;     /* 0x88 samples written so far */
    Sint32 curwpos;            /* 0x8C write position in the ring */
    Sint32 total_decsmpl;      /* 0x90 samples of the last step */
    Sint32 total_decdtlen;     /* 0x94 input bytes of the last step */
    Sint16 fmttype;            /* 0x98 ADXB_TYPE_* */
    Sint16 field_0x9A;         /* 0x9A fmttype of data without a header; 0: not allowed */
    Sint16 cdctype;            /* 0x9C encoding within the type */
    Uint8 pad9e[2];            /* 0x9E */
    Sint16 key[3];             /* 0xA0 key, km and ka for encrypted files */
    Sint16 extprm[3];          /* 0xA6 the same three of the snapshot */
    Sint16 dly[2][2];          /* 0xAC and its last samples */
    void *ahx;                 /* 0xB4 */
    Sint32 nsmpl;              /* 0xB8 */
    Sint32 nsmpl96;            /* 0xBC */
    Sint32 ainf_len;           /* 0xC0 */
    Uint8 ainf[16];            /* 0xC4 */
    Sint16 def_outvol;         /* 0xD4 */
    Sint16 def_pan[2];         /* 0xD6 */
    void *pl2;                 /* 0xDC Dolby Pro Logic II encoder (name inferred) */
    Uint8 pade0[8];            /* 0xE0 */
    Sint32 cb_nbyte;           /* 0xE8 total_decdtlen at the last callback */
    Sint32 field_0xEC;
    ADXB_DECODE_FUNC cb_func; /* 0xF0 */
    void *cb_obj;             /* 0xF4 */
} ADX_BASIC;
CHECK_SIZEOF(ADX_BASIC, 0xF8);

#define ADXB_MAX_OBJ 16

typedef ADX_BASIC *ADXB;

#ifdef __cplusplus
extern "C" {
#endif

/* adx_xpnd.c */
void ADXPD_ExecHndl(ADXPD xpd);
Sint32 ADXPD_GetNumBlk(ADXPD xpd);
void ADXPD_Reset(ADXPD xpd);
void ADXPD_Stop(ADXPD xpd);
void ADXPD_Start(ADXPD xpd);
Sint32 ADXPD_EntryPl2(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
Sint32 ADXPD_EntrySte(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
Sint32 ADXPD_EntryMono(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r);
Sint32 ADXPD_GetStat(ADXPD xpd);
void ADXPD_Destroy(ADXPD xpd);
void ADXPD_GetExtPrm(ADXPD xpd, Sint16 *key, Sint16 *km, Sint16 *ka);
void ADXPD_SetExtPrm(ADXPD xpd, Sint16 key, Sint16 km, Sint16 ka);
void ADXPD_GetDly(ADXPD xpd, Sint16 *idly, Sint16 *idly2);
void ADXPD_SetDly(ADXPD xpd, Sint16 *idly, Sint16 *idly2);
void ADXPD_SetCoef(ADXPD xpd, Sint32 sfreq, Sint32 cof);
ADXPD ADXPD_Create(void);
void ADXPD_Init(void);

/* adx_bsc.c */
void ADXB_ExecHndl(ADXB adxb);
void ADXB_ExecOneAdx(ADXB adxb);
void ADXB_EvokeDecode(ADXB adxb);
void ADXB_EndDecode(ADXB adxb);
void ADXB_CopyExtraBufMono(Sint16 *obuf, Sint32 obsize, Sint32 obdist, Sint32 nxsmpl);
void ADXB_CopyExtraBufSte(Sint16 *obuf, Sint32 obsize, Sint32 obdist, Sint32 nxsmpl);
void memcpy2(Sint16 *dst, const Sint16 *src, Sint32 nword);
void ADXB_EvokeExpandPl2(ADXB adxb, Sint32 nblk);
void ADXB_EvokeExpandSte(ADXB adxb, Sint32 nblk);
void ADXB_EvokeExpandMono(ADXB adxb, Sint32 nblk);
void ADXB_SetCbDec(ADXB adxb, ADXB_DECODE_FUNC func, void *obj);
void ADXB_SetExtString(ADXB adxb, const Char8 *str);
void ADXB_SetDefExtString(const Char8 *str);
Sint32 ADXB_GetDecNumSmpl(ADXB adxb);
Sint32 ADXB_GetDecDtLen(ADXB adxb);
void ADXB_Reset(ADXB adxb);
void ADXB_Stop(ADXB adxb);
void ADXB_Start(ADXB adxb);
void ADXB_EntryData(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
Sint32 ADXB_GetStat(ADXB adxb);
void ADXB_RestoreSnapshot(ADXB adxb);
void ADXB_TakeSnapshot(ADXB adxb);
Sint16 ADXB_GetDefPan(ADXB adxb, Sint32 chno);
Sint16 ADXB_GetDefOutVol(ADXB adxb);
Sint32 ADXB_GetAinfLen(ADXB adxb);
Sint32 ADXB_GetLpEndOfst(ADXB adxb);
Sint32 ADXB_GetLpEndPos(ADXB adxb);
Sint32 ADXB_GetLpStartOfst(ADXB adxb);
Sint32 ADXB_GetLpStartPos(ADXB adxb);
Sint32 ADXB_GetNumLoop(ADXB adxb);
Sint32 ADXB_GetTotalNumSmpl(ADXB adxb);
Sint32 ADXB_GetBlkSmpl(ADXB adxb);
Sint32 ADXB_GetOutBps(ADXB adxb);
Sint32 ADXB_GetFmtBps(ADXB adxb);
Sint32 ADXB_GetNumChan(ADXB adxb);
Sint32 ADXB_GetSfreq(ADXB adxb);
Sint32 ADXB_GetFormat(ADXB adxb);
Sint16 *ADXB_GetPcmBuf(ADXB adxb);
void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWR_FUNC func, void *obj);
Sint32 ADXB_DecodeHeader(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_SetDefPrm(ADXB adxb);
Sint32 ADXB_DecodeHeaderAdx(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_Destroy(ADXB adxb);
void ADXB_ClearAinf(ADXB adxb);
ADXB ADXB_Create(Sint32 maxnch, Sint16 *obuf, Sint32 bsize, Sint32 bdist);
void ADXB_Init(void);
Sint32 ADXB_GetDecErrMode(void);
void ADXB_SetDecErrMode(Sint32 mode);

/* adx_bahx.c */
void ADXB_AhxTermSupply(ADXB adxb);
void ADXB_ExecOneAhx(ADXB adxb);
void ADXB_SetAhxDecSmpl(ADXB adxb, Sint32 nsmpl);
void ADXB_SetAhxInSj(ADXB adxb, SJ sji);

/* adx_bwav.c, adx_baif.c, adx_bau.c */
void ADXB_ExecOneWav(ADXB adxb);
Sint32 ADXB_CheckWav(Sint8 *ibuf);
Sint32 ADX_DecodeInfoWav(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                         Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                         Sint32 *nsmpl_blk, Sint16 *cdc);
Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_ExecOneWav16(ADXB adxb);
void ADXB_ExecOneWav8(ADXB adxb);
void ADXB_ExecOneWav4(ADXB adxb);
void ADXB_ExecOneAiff(ADXB adxb);
Sint32 ADXB_CheckAiff(Sint8 *ibuf);
Sint32 ADX_DecodeInfoAiff(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                          Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                          Sint32 *nsmpl_blk);
Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_ExecOneAiff16(ADXB adxb);
void ADXB_ExecOneAiff8(ADXB adxb);
void ADXB_ExecOneAu(ADXB adxb);
Sint32 ADXB_CheckAu(Sint8 *ibuf);
Sint32 ADX_DecodeInfoAu(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                        Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                        Sint32 *nsmpl_blk, Sint32 *cdc);
Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
void ADXB_ExecOneAu16(ADXB adxb);
void ADXB_ExecOneAu8(ADXB adxb);
void ADXB_ExecOneAuUlaw(ADXB adxb);

/* adx_bsps.c */
Sint32 ADXB_CheckSpsd(Sint8 *ibuf);
void ADXB_ExecOneSpsd(ADXB adxb);
Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen);
Sint32 ADX_DecodeInfoSpsd(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                          Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                          Sint32 *nsmpl_blk, Sint16 *cdc);

#ifdef __cplusplus
}
#endif

#endif
