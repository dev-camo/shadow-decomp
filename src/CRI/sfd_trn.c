/* CRI Sofdec (sfd_trn.c): the drivers of a handle, the buffers that connect them (one driver writes
 * a buffer, another one reads it), and the calls of a driver's functions by their number. */
#include <stddef.h>

#include "CRI/sfd.h"

#define SFTRN_TRIF_NUM 15

static Sint32 sftrn_CallTrEntry(const SFD_TR_IF **trif, Sint32 fn);
static void sftrn_InitTrData(SFD_TR *tr, const SFD_TR_IF *trif);
static Sint32 sftrn_BuildAll(SFD sfd, const SFD_TR_IF **trif);
static void sftrn_BuildSystem(SFD sfd, const SFD_TR_IF **trif);
static void sftrn_BuildVideo(SFD sfd, const SFD_TR_IF **trif);
static void sftrn_BuildAudio(SFD sfd, const SFD_TR_IF **trif);
static void sftrn_BuildUsr(SFD sfd, const SFD_TR_IF **trif);
static void sftrn_ConnTrnBuf0(SFD sfd, Sint32 trn, Sint32 buf);
static void sftrn_ConnTrnBufV(SFD sfd, Sint32 trn, Sint32 buf);
static void sftrn_ConnTrnBufA(SFD sfd, Sint32 trn, Sint32 buf);
static void sftrn_ConnTrnBufU(SFD sfd, Sint32 trn, Sint32 buf);
static void sftrn_ConnTrnBuf(SFD sfd, Sint32 trn, Sint32 n, Sint32 buf);
static void sftrn_ConnBufTrn(SFD sfd, Sint32 buf, Sint32 trn);

Sint32 SFTRN_Init(SFTRN_TRIF_TBL *dst, SFTRN_TRIF_TBL *src) {
    *dst = *src;
    return sftrn_CallTrEntry(src->tbl, SFD_TR_INIT);
}

Sint32 SFTRN_Finish(SFTRN_TRIF_TBL *tbl) {
    return sftrn_CallTrEntry(tbl->tbl, SFD_TR_FINISH);
}

/* Calls a function of every driver in the library's table until one fails. (PS2 0x1B93C8) */
static Sint32 sftrn_CallTrEntry(const SFD_TR_IF **trif, Sint32 fn) {
    Sint32 ret;
    Sint32 i;

    ret = 0;
    for (i = 0; i < SFTRN_TRIF_NUM; i++) {
        if (trif[i] == NULL) {
            break;
        }
        ret = trif[i]->functions[fn](0, 0, 0, 0);
        if (ret != 0) {
            break;
        }
    }
    return ret;
}

/* `x` is the second SFD_Create argument, which sfply_InitHn passes on but this function never
 * reads. */
Sint32 SFTRN_InitHn(SFD sfd, SFD_TR *tr, SFD_CREPRM *prm, Sint32 x) {
    const SFD_TR_IF **trif = prm->trif_tbl;
    Sint32 i;

    for (i = 0; i < SFD_TR_NUM; i++) {
        tr[i].hn = NULL;
        sftrn_InitTrData(&tr[i], trif[i]);
    }
    if (sftrn_BuildAll(sfd, trif) != 0) {
        return SFLIB_SetErr(sfd, 0xFF000302);
    }
    return 0;
}

/* (PS2 0x1B9500) */
static void sftrn_InitTrData(SFD_TR *tr, const SFD_TR_IF *trif) {
    Sint32 i;

    tr->termflg = 0;
    tr->prepflg = 0;
    tr->trif = trif;
    tr->bufin = SFD_BUF_NUM; /* none */
    for (i = 0; i < 3; i++) {
        tr->bufout[i] = SFD_BUF_NUM;
    }
    tr->endpos = -1;
}

/* Connects the drivers and their buffers. The input fills the buffer of the first driver there is:
 * that of the system stream, or, for a movie with nothing else, the video's, the sound's or the
 * user's. Returns -1 when there is none. */
static Sint32 sftrn_BuildAll(SFD sfd, const SFD_TR_IF **trif) {
    if (trif[SFMPS_TR] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFMEM_TR, SFBUF_SYSTEM);
        sftrn_BuildSystem(sfd, trif);
    } else if (trif[SFMPV_TR] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFMEM_TR, SFBUF_VIDEO);
        sftrn_BuildVideo(sfd, trif);
        SFSET_SetCond(sfd, SFD_COND_AUDIO_ON, 0);
        sfd->cond_def[SFD_COND_AUDIO_ON] = 0;
    } else if (trif[SFADXT_TR] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFMEM_TR, SFBUF_AUDIO);
        sftrn_BuildAudio(sfd, trif);
        SFSET_SetCond(sfd, SFD_COND_VIDEO_ON, 0);
        sfd->cond_def[SFD_COND_VIDEO_ON] = 0;
    } else if (trif[SFUO_TR] != NULL) {
        sftrn_ConnTrnBuf0(sfd, SFMEM_TR, SFBUF_UO);
        sftrn_BuildUsr(sfd, trif);
        SFSET_SetCond(sfd, SFD_COND_AUDIO_ON, 0);
        SFSET_SetCond(sfd, SFD_COND_VIDEO_ON, 0);
        sfd->cond_def[SFD_COND_AUDIO_ON] = 0;
        sfd->cond_def[SFD_COND_VIDEO_ON] = 0;
    } else {
        return -1;
    }
    return 0;
}

/* The system stream's driver divides the stream among the others. Video or sound without a driver
 * is switched off. */
static void sftrn_BuildSystem(SFD sfd, const SFD_TR_IF **trif) {
    sftrn_ConnBufTrn(sfd, SFBUF_SYSTEM, SFMPS_TR);
    if (trif[SFMPV_TR] != NULL) {
        sftrn_ConnTrnBufV(sfd, SFMPS_TR, SFBUF_VIDEO);
        sftrn_BuildVideo(sfd, trif);
    } else {
        SFSET_SetCond(sfd, SFD_COND_VIDEO_ON, 0);
        sfd->cond_def[SFD_COND_VIDEO_ON] = 0;
    }
    if (trif[SFADXT_TR] != NULL) {
        sftrn_ConnTrnBufA(sfd, SFMPS_TR, SFBUF_AUDIO);
        sftrn_BuildAudio(sfd, trif);
    } else {
        SFSET_SetCond(sfd, SFD_COND_AUDIO_ON, 0);
        sfd->cond_def[SFD_COND_AUDIO_ON] = 0;
    }
    if (trif[SFUO_TR] != NULL) {
        sftrn_ConnTrnBufU(sfd, SFMPS_TR, SFBUF_UO);
        sftrn_BuildUsr(sfd, trif);
    }
}

/* From the video's buffer to the decoder, through the filter if there is one, and to the output.
 * (PS2 0x1B9758) */
static void sftrn_BuildVideo(SFD sfd, const SFD_TR_IF **trif) {
    sftrn_ConnBufTrn(sfd, SFBUF_VIDEO, SFMPV_TR);
    sftrn_ConnTrnBuf0(sfd, SFMPV_TR, SFBUF_VFRM);
    if (trif[SFVFLT_TR] != NULL) {
        sftrn_ConnBufTrn(sfd, SFBUF_VFRM, SFVFLT_TR);
        sftrn_ConnTrnBuf0(sfd, SFVFLT_TR, SFBUF_VFLT);
        sftrn_ConnBufTrn(sfd, SFBUF_VFLT, SFVOM_TR);
    } else {
        sftrn_ConnBufTrn(sfd, SFBUF_VFRM, SFVOM_TR);
    }
}

/* (PS2 0x1B97F8) */
static void sftrn_BuildAudio(SFD sfd, const SFD_TR_IF **trif) {
    sftrn_ConnBufTrn(sfd, SFBUF_AUDIO, SFADXT_TR);
    sftrn_ConnTrnBuf0(sfd, SFADXT_TR, SFBUF_AOUT);
    if (trif[SFAFLT_TR] != NULL) {
        sftrn_ConnBufTrn(sfd, SFBUF_AOUT, SFAFLT_TR);
        sftrn_ConnTrnBuf0(sfd, SFAFLT_TR, SFBUF_AFLT);
        sftrn_ConnBufTrn(sfd, SFBUF_AFLT, SFAOAP_TR);
    } else {
        sftrn_ConnBufTrn(sfd, SFBUF_AOUT, SFAOAP_TR);
    }
}

/* (PS2 0x1B9898) */
static void sftrn_BuildUsr(SFD sfd, const SFD_TR_IF **trif) {
    sftrn_ConnBufTrn(sfd, SFBUF_UO, SFUO_TR);
}

/* (PS2 0x1B98B8) */
static void sftrn_ConnTrnBuf0(SFD sfd, Sint32 trn, Sint32 buf) {
    sftrn_ConnTrnBuf(sfd, trn, 0, buf);
}

/* (PS2 0x1B98D8) */
static void sftrn_ConnTrnBufV(SFD sfd, Sint32 trn, Sint32 buf) {
    sftrn_ConnTrnBuf(sfd, trn, 0, buf);
}

/* (PS2 0x1B98F8) */
static void sftrn_ConnTrnBufA(SFD sfd, Sint32 trn, Sint32 buf) {
    sftrn_ConnTrnBuf(sfd, trn, 1, buf);
}

/* (PS2 0x1B9918) */
static void sftrn_ConnTrnBufU(SFD sfd, Sint32 trn, Sint32 buf) {
    sftrn_ConnTrnBuf(sfd, trn, 2, buf);
}

/* Driver trn writes its n-th output to buffer buf. (PS2 0x1B9938) */
static void sftrn_ConnTrnBuf(SFD sfd, Sint32 trn, Sint32 n, Sint32 buf) {
    sfd->tr[trn].bufout[n] = buf;
    sfd->buf[buf].in_tr = trn;
}

/* Driver trn reads buffer buf. (PS2 0x1B9978) */
static void sftrn_ConnBufTrn(SFD sfd, Sint32 buf, Sint32 trn) {
    sfd->buf[buf].out_tr = trn;
    sfd->tr[trn].bufin = buf;
}

/* Calls a function of every driver of the handle until one fails. */
Sint32 SFTRN_CallTrSetup(SFD sfd, Sint32 fn) {
    Sint32 i;
    SFD_TR *tr;
    Sint32 ret;

    ret = 0;
    tr = sfd->tr;
    for (i = 0; i < SFD_TR_NUM; i++, tr++) {
        if (tr->trif != NULL) {
            ret = tr->trif->functions[fn](sfd, 0, 0, 0);
            if (ret != 0) {
                break;
            }
        }
    }
    return ret;
}

/* Calls a function of one driver; returns 0 when the handle does not have the driver. */
Sint32 SFTRN_CallTrtTrif(SFD sfd, Sint32 strm, Sint32 fn, Sint32 a, Sint32 b) {
    const SFD_TR_IF *trif;

    trif = sfd->tr[strm].trif;
    if (trif == NULL) {
        return 0;
    }
    return trif->functions[fn](sfd, a, b, 0);
}

void SFTRN_SetPrepFlg(SFD sfd, Sint32 strm, Sint32 flg) {
    sfd->tr[strm].prepflg = flg;
}

Sint32 SFTRN_GetPrepFlg(SFD sfd, Sint32 strm) {
    return sfd->tr[strm].prepflg;
}

void SFTRN_SetTermFlg(SFD sfd, Sint32 strm, Sint32 flg) {
    sfd->tr[strm].termflg = flg;
}

/* Per-driver flags: termflg marks the end of the stream, prepflg that the driver is prepared. */
Sint32 SFTRN_GetTermFlg(SFD sfd, Sint32 strm) {
    return sfd->tr[strm].termflg;
}

/* Whether the handle has the driver. */
Sint32 SFTRN_IsSetup(SFD sfd, Sint32 strm) {
    return sfd->tr[strm].trif != NULL;
}
