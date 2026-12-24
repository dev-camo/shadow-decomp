#ifndef CRI_ADX_T_H
#define CRI_ADX_T_H

/* CRI ADXT, the playback of ADX sound from a file, a list of files, memory or a stream joint
 * (adx_tlk.c and the other files named below). */
#include "CRI/cri_xpt.h"
#include "CRI/adx_amp.h"
#include "CRI/adx_rna.h"
#include "CRI/adx_sjd.h"
#include "CRI/adx_stm.h"
#include "CRI/lsc.h"
#include "CRI/sj.h"
#include "layout_check.h"

#define ADXT_MAX_OBJ 16
#define ADXT_MAX_NCH 2
#define ADXT_MIN_BUFDATA 64 /* alignment of the work area */

/* bytes of a sector of the disc */
#define ADXT_SCT_SIZE 0x800

/* The buffer for the file has some bytes behind its end, so that a block is never in two parts.
 * Those for the output have the size and the distance from one to the next in samples. */
#define ADXT_IBUF_XLEN 36
#define ADXT_OBUF_SIZE 0x2000
#define ADXT_OBUF_DIST 0x2060
#define ADXT_RNABUF_SIZE 0x1000
#define ADXT_CALC_OBUFSIZE(nch) ((ADXT_OBUF_DIST + ADXT_RNABUF_SIZE) * (nch) * sizeof(Sint16))

/* ADXT_SetSvrFreq: calls of the server per second */
#define ADXT_DEF_SVRFREQ 60

/* sectors that are loaded before playback starts */
#define ADXT_PREP_RDSCT 25

/* ADXT_SetOutPan */
#define ADXT_PAN_LEFT -15
#define ADXT_PAN_CENTER 0
#define ADXT_PAN_RIGHT 15
#define ADXT_PAN_AUTO -128 /* left and right for two channels, else in the middle */

/* ADXT_SetOutVol */
#define ADXT_DEF_OUTVOL 0

/* ADX_TALK.stat */
#define ADXT_STAT_STOP 0
#define ADXT_STAT_DECINFO 1
#define ADXT_STAT_PREP 2
#define ADXT_STAT_PLAYING 3
#define ADXT_STAT_DECEND 4
#define ADXT_STAT_PLAYEND 5
#define ADXT_STAT_ERROR 6

/* ADX_TALK.pmode: where the data comes from */
#define ADXT_PMODE_FNAME 0
#define ADXT_PMODE_AFS 1
#define ADXT_PMODE_MEM 2
#define ADXT_PMODE_SJ 3
#define ADXT_PMODE_SLFILE 4 /* a list of files */

/* ADX_TALK.ercode */
#define ADXT_ERR_OK 0
#define ADXT_ERR_SHRTBUF -1
#define ADXT_ERR_SNDBLK -2

/* ADXT_SetAutoRcvr: what happens after an error */
#define ADXT_RMODE_NOACT 0
#define ADXT_RMODE_STOP 1
#define ADXT_RMODE_REPLAY 2

typedef struct _adx_talk {
    Sint8 used;                  /* 0x00 */
    Sint8 stat;                  /* 0x01 ADXT_STAT_* */
    Sint8 pmode;                 /* 0x02 ADXT_PMODE_* */
    Sint8 maxnch;                /* 0x03 */
    ADXSJD sjd;                  /* 0x04 decoder */
    ADXSTM stm;                  /* 0x08 stream controller */
    ADXRNA rna;                  /* 0x0C sound output */
    SJ sjf;                      /* 0x10 joint of the file's data */
    SJ sji;                      /* 0x14 decoder's input */
    SJ sjo[ADXT_MAX_NCH];        /* 0x18 decoder's output, one per channel */
    Sint8 *ibuf;                 /* 0x20 ring buffer of sjf */
    Sint32 ibuflen;              /* 0x24 its size */
    Sint32 ibufxlen;             /* 0x28 and the extra area behind it */
    Sint16 *obuf;                /* 0x2C ring buffers of the output */
    Sint32 obufsize;             /* 0x30 size of one in samples */
    Sint32 obufdist;             /* 0x34 samples from one to the next */
    Sint32 svrfreq;              /* 0x38 server calls per second */
    Sint16 maxsct;               /* 0x3C size of the input buffer in sectors */
    Sint16 minsct;               /* 0x3E sectors below which it is loaded again (85 %) */
    Sint16 outvol;               /* 0x40 */
    Sint16 outpan[ADXT_MAX_NCH]; /* 0x42 */
    Sint16 outbal;               /* 0x46 output balance, -15..15 (inferred) */
    Sint32 maxdecsmpl;           /* 0x48 samples decoded per server call */
    Sint32 lpcnt;                /* 0x4C loops done */
    Sint32 lp_skiplen;           /* 0x50 bytes behind the loop's end in its sector */
    Sint32 trp;                  /* 0x54 */
    Sint32 wpos;                 /* 0x58 */
    Sint32 mofst;                /* 0x5C */
    Sint16 ercode;               /* 0x60 ADXT_ERR_* */
    Sint32 edecpos;              /* 0x64 error check: decode position of the last call */
    Sint16 edeccnt;              /* 0x68 and calls without progress of the decoder */
    Sint16 eshrtcnt;             /* 0x6A and with too little input */
    Sint8 lpflg;                 /* 0x6C loop flag */
    Sint8 autorcvr;              /* 0x6D ADXT_RMODE_* */
    Sint8 fltmode;               /* 0x6E */
    Sint8 execflag;              /* 0x6F */
    Sint8 pstwait_flag;          /* 0x70 wait before the playback (ADXT_SetWaitPlayStart) */
    Sint8 pstready_flag;         /* 0x71 enough is decoded to start (ADXT_IsReadyPlayStart) */
    Sint8 pause_flag;            /* 0x72 */
    ADXAMP amp;                  /* 0x74 amplitude analysis */
    SJ ampsji[ADXT_MAX_NCH];     /* 0x78 its input and output */
    SJ ampsjo[ADXT_MAX_NCH];     /* 0x80 */
    Sint32 time_ofst;            /* 0x88 ADXT_SetTimeOfst */
    Sint32 lesct;                /* 0x8C sector of the loop's end */
    Sint32 trpnsmpl;             /* 0x90 */
    LSC lsc;                     /* 0x94 load scheduler */
    Sint8 lnkflg;                /* 0x98 linked (concatenated) files */
    Sint8 rsv;                   /* 0x99 */
    Sint16 rsv2;                 /* 0x9A */
    Uint32 tvofst;               /* 0x9C time at the last start or pause, in 1/adxt_time_unit */
    Uint32 svcnt;                /* 0xA0 adxt_vsync_cnt at that time */
    Uint32 decofst;              /* 0xA4 samples decoded in front of the current linked file */
    Sint8 stmstart;              /* 0xA8 start the stream when the decoder is ready (inferred) */
    Sint8 apply_def_flag;        /* 0xA9 use the volume and pan of the header (inferred) */
    Char8 *fnamebuf;             /* 0xAC the handle's copy of a file name, behind ibuf (inferred) */
    void *stm_fname;             /* 0xB0 arguments of the pending adxt_start_stm (inferred) */
    void *stm_dir;               /* 0xB4 */
    Sint32 stm_ofst;             /* 0xB8 */
    Sint32 stm_nsct;             /* 0xBC */
    Sint32 lpoffpos;             /* 0xC0 loop flag off: no jump back to the loop's start once that
                                * many bytes are decoded (inferred) */
} ADX_TALK;
CHECK_SIZEOF(ADX_TALK, 0xC4);

typedef ADX_TALK *ADXT;

/* Called when a player has read the header of its sound (ADXT_SetCbEndDecInfo). */
typedef void (*ADXT_ENDDECINFO_FUNC)(ADXT adxt, Sint32 sfreq, Sint32 nch, Sint32 nsmpl);

#ifdef __cplusplus
extern "C" {
#endif

/* adx_inis.c */
extern ADX_TALK adxt_obj[ADXT_MAX_OBJ];
extern const Char8 adxt_build[];
extern Sint32 adxt_init_cnt;
extern Sint32 adxt_svr_main_id;
extern Sint32 adxt_output_mono_flag;
extern Sint32 adxt_svr_fs_id;
extern Sint32 adxt_vsync_cnt;
void ADXT_Init(void);
void ADXT_Finish(void);

/* adx_stmc.c */
void ADXT_SetupRtimeNumStm(Sint32 num);
void ADXT_SetupNrmlNumStm(Sint32 num);
void ADXT_SetNumRetry(Sint32 num);

/* adx_tlk.c, adx_fsvr.c */
void ADXT_ExecServer(void);
void ADXT_ExecFsSvr(void);
void ADXT_DestroyAll(void);
void ADXT_SetDefSvrFreq(Sint32 freq);

/* adx_tlk.c */
void ADXT_SetEosSct(Sint32 sct);
ADXT ADXT_Create(Sint32 maxnch, void *work, Sint32 worksize);
void ADXT_Destroy(ADXT adxt);
void adxt_start_sj(ADXT adxt, SJ sj);
void adxt_start_stm(ADXT adxt, void *fname, void *dir, Sint32 ofst, Sint32 nsct);
void ADXT_StartSj(ADXT adxt, SJ sj);
void ADXT_StopWithoutLsc(ADXT adxt);
void ADXT_Stop(ADXT adxt);
Sint32 ADXT_GetStat(ADXT adxt);
void ADXT_SetTimeMode(Sint32 mode);
void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale);
Sint32 ADXT_GetTimeReal(ADXT adxt);
Sint32 ADXT_GetNumSmpl(ADXT adxt);
Sint32 ADXT_GetSfreq(ADXT adxt);
Sint32 ADXT_GetNumChan(ADXT adxt);
Sint32 ADXT_GetHdrLen(ADXT adxt);
Sint32 ADXT_GetFmtBps(ADXT adxt);
void ADXT_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan);
Sint32 ADXT_GetOutPan(ADXT adxt, Sint32 ch);
void ADXT_SetOutVol(ADXT adxt, Sint32 vol);
Sint32 ADXT_GetOutVol(ADXT adxt);
void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq);
void ADXT_SetReloadTime(ADXT adxt, float time, Sint32 nch, Sint32 sfreq);
void ADXT_ResetReloadTime(ADXT adxt);
void ADXT_SetReloadSct(ADXT adxt, Sint32 minsct);
Sint32 ADXT_GetNumSctIbuf(ADXT adxt);
Sint32 ADXT_GetNumSmplObuf(ADXT adxt, Sint32 chno);
float ADXT_GetIbufRemainTime(ADXT adxt);
Sint32 ADXT_IsIbufSafety(ADXT adxt);
void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rmode);
Sint32 ADXT_IsCompleted(ADXT adxt);
Sint32 ADXT_GetErrCode(ADXT adxt);
void ADXT_ClearErrCode(ADXT adxt);
Sint32 ADXT_GetLpCnt(ADXT adxt);
void ADXT_SetLpFlg(ADXT adxt, Sint32 flg);
SJ ADXT_GetInputSj(ADXT adxt);
void ADXT_SetWaitPlayStart(ADXT adxt, Sint32 flg);
Sint32 ADXT_IsReadyPlayStart(ADXT adxt);
void ADXT_Pause(ADXT adxt, Sint32 sw);
Sint32 ADXT_GetStatPause(ADXT adxt);
void ADXT_SetTranspose(ADXT adxt, Sint32 transps, Sint32 detune);
void ADXT_GetTranspose(ADXT adxt, Sint32 *transps, Sint32 *detune);
void ADXT_TermSupply(ADXT adxt);
Sint32 ADXT_DiscardSmpl(ADXT adxt, Sint32 nsmpl);
void ADXT_SetTimeOfst(ADXT adxt, Sint32 ofst);
void ADXT_SetLnkSw(ADXT adxt, Sint32 sw);
Sint32 ADXT_GetDecNumSmpl(ADXT adxt);
Sint32 ADXT_GetDecDtLen(ADXT adxt);
void ADXT_SetCbDec(ADXT adxt, void (*func)(void *obj, Sint32 ibyte, Sint32 obyte), void *obj);
Sint32 ADXT_IsHeader(Sint8 *adr, Sint32 siz, Sint32 *hdrsiz);
Sint32 ADXT_IsEndcode(Sint8 *adr, Sint32 siz, Sint32 *endsiz);
Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl);
void ADXT_SetOutputMono(Sint32 flag);
void ADXT_SetKeyString(ADXT adxt, Char8 *str);

/* adx_tlk2.c */
void ADXT_StartAfs(ADXT adxt, Sint32 patid, Sint32 fid);
void ADXT_StartFname(ADXT adxt, Char8 *fname);

/* adx_gc.c */
void ADXGC_SetAdjsfreqFlg(ADXT adxt, Sint32 flg);

/* adx_sfa.c */
void SFA_Init(void);
void SFA_Finish(void);

/* adx_lsc.c */
void ADXT_EntryFname(ADXT adxt, Char8 *fname);
void ADXT_EntryFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct);
void ADXT_EntryAfs(ADXT adxt, Sint32 patid, Sint32 fid);
void ADXT_StartSeamless(ADXT adxt);
void ADXT_SetSeamlessLp(ADXT adxt, Sint32 flg);
void ADXT_StartFnameLp(ADXT adxt, Char8 *fname);
void ADXT_StartFnameRangeLp(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct);
void ADXT_StartAfsLp(ADXT adxt, Sint32 patid, Sint32 fid);
void ADXT_ReleaseSeamless(ADXT adxt);
Sint32 ADXT_GetNumFiles(ADXT adxt);
void ADXT_ResetEntry(ADXT adxt);
void ADXT_ExecLscSvr(void);

/* adx_tsvr.c */
void adxt_trap_entry_lps(void *obj);
void adxt_trap_entry(void *obj);
void adxt_eos_entry(void *obj);
void adxt_set_outpan(ADXT adxt);
void adxt_nlp_trap_entry(void *obj);
void adxt_stat_decinfo(ADXT adxt);
ADXT_ENDDECINFO_FUNC ADXT_SetCbEndDecInfo(ADXT_ENDDECINFO_FUNC func);
void adxt_stat_prep(ADXT adxt);
void adxt_stat_playing(ADXT adxt);
void adxt_stat_decend(ADXT adxt);
void adxt_stat_playend(ADXT adxt);
void ADXT_ExecRdErrChk(ADXT adxt);
void ADXT_ExecRdCompChk(ADXT adxt);
void ADXT_ExecHndl(ADXT adxt);
void adxt_ExecHndl(ADXT adxt);

/* adx_insh.c */
void ADXT_InsertHdrSfa(ADXT adxt, Sint32 nch, Sint32 sfreq, Sint32 nsmpl);

#ifdef __cplusplus
}
#endif

#endif
