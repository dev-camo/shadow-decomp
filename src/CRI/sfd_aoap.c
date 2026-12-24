/* CRI Sofdec (sfd_aoap.c): the automatic sound output (SFD_tr_ao_auto_p). The driver for the sound
 * (sfd_adxt.c) plays by itself, so this one only passes on start, stop, pause and standby, and the
 * volume and speed through the functions that the other has entered in SFAOAP. */
#include <stddef.h>

#include "CRI/sfd.h"

static Sint32 SFAOAP_Init(void);
static Sint32 SFAOAP_Finish(void);
static Sint32 SFAOAP_ExecServer(SFD sfd);
static Sint32 SFAOAP_Create(SFD sfd);
static Sint32 SFAOAP_Destroy(void);
static Sint32 SFAOAP_Standby(SFD sfd);
static Sint32 SFAOAP_Start(SFD sfd);
static Sint32 SFAOAP_Stop(SFD sfd);
static Sint32 SFAOAP_Pause(SFD sfd, Sint32 sw);
static Sint32 SFAOAP_GetWrite(SFD sfd);
static Sint32 SFAOAP_AddWrite(SFD sfd);
static Sint32 SFAOAP_GetRead(SFD sfd);
static Sint32 SFAOAP_AddRead(SFD sfd);
static Sint32 SFAOAP_Seek(void);

const SFD_TR_IF SFD_tr_ao_auto_p = {{
    SFAOAP_Init,
    SFAOAP_Finish,
    SFAOAP_ExecServer,
    SFAOAP_Create,
    SFAOAP_Destroy,
    SFAOAP_Standby,
    SFAOAP_Start,
    SFAOAP_Stop,
    SFAOAP_Pause,
    SFAOAP_GetWrite,
    SFAOAP_AddWrite,
    SFAOAP_GetRead,
    SFAOAP_AddRead,
    SFAOAP_Seek,
}};

static Sint32 sfaoap_OutputServer(SFD sfd);
static void sfaoap_ChkPrepFlg(SFD sfd);
static void sfaoap_ChkTermFlg(SFD sfd);
static Sint32 sfaoap_InitInf(SFAOAP *aoap);

/* In tenths of a decibel. */
void SFD_SetOutVol(SFD sfd, Sint32 vol) {
    SFAOAP *aoap;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF0001A3);
        return;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) != 0) {
        aoap = sfd->tr[SFAOAP_TR].hn;
        aoap->SetOutVol(sfd, vol);
    }
}

/* 0 when there is no sound. */
Sint32 SFD_GetOutVol(SFD sfd) {
    SFAOAP *aoap;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF0001A4);
        return 0;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    aoap = sfd->tr[SFAOAP_TR].hn;
    return aoap->GetOutVol(sfd);
}

void SFAOAP_SetSpeed(SFD sfd, Sint32 speed) {
    SFAOAP *aoap;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) != 0) {
        aoap = sfd->tr[SFAOAP_TR].hn;
        if (aoap->SetSpeed != NULL) {
            aoap->SetSpeed(sfd, speed);
        }
    }
}

static Sint32 SFAOAP_Init(void) {
    return 0;
}

static Sint32 SFAOAP_Finish(void) {
    return 0;
}

static Sint32 SFAOAP_ExecServer(SFD sfd) {
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    return sfaoap_OutputServer(sfd);
}

static Sint32 sfaoap_OutputServer(SFD sfd) {
    sfaoap_ChkPrepFlg(sfd);
    sfaoap_ChkTermFlg(sfd);
    return 0;
}

static void sfaoap_ChkPrepFlg(SFD sfd) {
    if (SFTRN_GetPrepFlg(sfd, SFAOAP_TR) == 1) {
        return;
    }
    if (SFBUF_GetPrepFlg(sfd, sfd->tr[SFAOAP_TR].bufin) == 1) {
        SFTRN_SetPrepFlg(sfd, SFAOAP_TR, 1);
    }
}

static void sfaoap_ChkTermFlg(SFD sfd) {
    if (SFTRN_GetTermFlg(sfd, SFAOAP_TR) == 1) {
        return;
    }
    if (SFBUF_GetTermFlg(sfd, sfd->tr[SFAOAP_TR].bufin) == 1) {
        SFTRN_SetTermFlg(sfd, SFAOAP_TR, 1);
    }
}

/* The driver for the sound enters its functions in sfd->aoap (SFADXT_Create). */
static Sint32 SFAOAP_Create(SFD sfd) {
    SFAOAP *aoap;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    aoap = sfd->tr[SFAOAP_TR].hn = &sfd->aoap;
    return sfaoap_InitInf(aoap);
}

static Sint32 sfaoap_InitInf(SFAOAP *aoap) {
    return 0;
}

static Sint32 SFAOAP_Destroy(void) {
    return 0;
}

static Sint32 SFAOAP_Standby(SFD sfd) {
    Sint32 err;
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    err = SFTRN_CallTrtTrif(sfd, SFADXT_TR, SFD_TR_STANDBY, 0, 0);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static Sint32 SFAOAP_Start(SFD sfd) {
    Sint32 err;
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    err = SFTRN_CallTrtTrif(sfd, SFADXT_TR, SFD_TR_START, 0, 0);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static Sint32 SFAOAP_Stop(SFD sfd) {
    Sint32 err;
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    err = SFTRN_CallTrtTrif(sfd, SFADXT_TR, SFD_TR_STOP, 0, 0);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static Sint32 SFAOAP_Pause(SFD sfd, Sint32 sw) {
    Sint32 err;
    Sint32 ret;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    err = SFTRN_CallTrtTrif(sfd, SFADXT_TR, SFD_TR_PAUSE, sw, 0);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static Sint32 SFAOAP_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000A01);
}

static Sint32 SFAOAP_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000A01);
}

static Sint32 SFAOAP_GetRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000A01);
}

static Sint32 SFAOAP_AddRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000A01);
}

static Sint32 SFAOAP_Seek(void) {
    return 0;
}
