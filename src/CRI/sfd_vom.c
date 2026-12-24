/* CRI Sofdec manual video output driver (sfd_vom.c, SFD_tr_vo_manu, driver slot SFVOM_TR): the
 * application pulls frames itself (SFD_GetFrm / SFD_RelFrm). GetRead forwards to the frame table
 * buffer for the next decoded frame (in STBY/PLAYING only; no time check here), AddRead returns it
 * to the video decoder's pool. */
#include <stddef.h>

#include "CRI/sfd.h"

static void sfvom_ChkTermFlg(SFD sfd);
static Bool sfvom_IsTerm(SFD sfd);
static void sfvom_ChkPrepFlg(SFD sfd);
static Bool sfvom_IsPrepEnd(SFD sfd);
static Sint32 sfvom_OutputServer(SFD sfd);

static Sint32 SFVOM_Init(void) {
    return 0;
}

static Sint32 SFVOM_Finish(void) {
    return 0;
}

static Sint32 SFVOM_ExecServer(SFD sfd) {
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        return 0;
    }
    sfvom_ChkTermFlg(sfd);
    ret = sfvom_OutputServer(sfd);
    sfvom_ChkPrepFlg(sfd);
    return ret;
}

/* (PS2 0x1BAB88) */
static void sfvom_ChkTermFlg(SFD sfd) {
    if (SFTRN_GetTermFlg(sfd, SFVOM_TR) != 1 &&
        SFBUF_GetTermFlg(sfd, sfd->tr[SFVOM_TR].bufin) == 1 && sfvom_IsTerm(sfd)) {
        SFTRN_SetTermFlg(sfd, SFVOM_TR, 1);
    }
}

/* The video has ended when the clock has passed its end, or at once when there is no clock.
 * (PS2 0x1BAC08) */
static Bool sfvom_IsTerm(SFD sfd) {
    if (SFSET_GetCond(sfd, SFD_COND_SYNCMODE) == SFD_SYNCMODE_NONE) {
        return TRUE;
    }
    if (SFTIM_IsVideoTerm(sfd) == 0) {
        return FALSE;
    }
    return TRUE;
}

/* (PS2 0x1BAC50) */
static void sfvom_ChkPrepFlg(SFD sfd) {
    if (SFTRN_GetPrepFlg(sfd, SFVOM_TR) != 1 &&
        SFBUF_GetPrepFlg(sfd, sfd->tr[SFVOM_TR].bufin) == 1 && sfvom_IsPrepEnd(sfd)) {
        SFTRN_SetPrepFlg(sfd, SFVOM_TR, 1);
    }
}

/* (PS2 0x1BACD0) */
static Bool sfvom_IsPrepEnd(SFD sfd) {
    return TRUE;
}

/* (PS2 0x1BACD8) */
static Sint32 sfvom_OutputServer(SFD sfd) {
    return 0;
}

static Sint32 SFVOM_Create(void) {
    return 0;
}

static Sint32 SFVOM_Destroy(void) {
    return 0;
}

static Sint32 SFVOM_Standby(void) {
    return 0;
}

static Sint32 SFVOM_Start(void) {
    return 0;
}

static Sint32 SFVOM_Stop(void) {
    return 0;
}

static Sint32 SFVOM_Pause(void) {
    return 0;
}

/* Not supported: error 0xFF000701. */
static Sint32 SFVOM_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000701);
}

/* Not supported: error 0xFF000701. */
static Sint32 SFVOM_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000701);
}

/* SFD_GetFrm: in STBY/PLAYING asks the frame table for the oldest decoded frame. */
static Sint32 SFVOM_GetRead(SFD sfd, void **frm, Sint32 arg) {
    Sint32 ret;
    Sint32 err;

    if ((Uint32)(sfd->stat - SFD_STAT_STBY) > SFD_STAT_PLAYING - SFD_STAT_STBY) {
        *frm = NULL;
        return 0;
    }
    ret = SFBUF_VfrmGetRead(sfd, sfd->tr[SFVOM_TR].bufin, frm, arg);
    err = 0;
    if (ret != 0) {
        err = ret;
    }
    return err;
}

/* SFD_RelFrm: gives the frame back to the video decoder through the frame table buffer. */
static Sint32 SFVOM_AddRead(SFD sfd, void *frm, Sint32 arg) {
    return SFBUF_VfrmAddRead(sfd, sfd->tr[SFVOM_TR].bufin, frm, arg);
}

/* No seek (0). */
static Sint32 SFVOM_Seek(void) {
    return 0;
}

const SFD_TR_IF SFD_tr_vo_manu = {{
    SFVOM_Init,
    SFVOM_Finish,
    SFVOM_ExecServer,
    SFVOM_Create,
    SFVOM_Destroy,
    SFVOM_Standby,
    SFVOM_Start,
    SFVOM_Stop,
    SFVOM_Pause,
    SFVOM_GetWrite,
    SFVOM_AddWrite,
    SFVOM_GetRead,
    SFVOM_AddRead,
    SFVOM_Seek,
}};
