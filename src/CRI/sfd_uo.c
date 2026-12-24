/* CRI Sofdec (sfd_uo.c): the driver for the user output (SFD_tr_uo): copies private packets, such
 * as the additional information, into the joints that the user has set with SFD_SetUsrSj. The MW
 * player sets one for channel 2. */
#include <stddef.h>

#include "CRI/sfd.h"

static void sfuo_ChkTermFlg(SFD sfd);
static Bool sfuo_IsTerm(SFD sfd);
static void sfuo_ChkPrepFlg(SFD sfd);
static Bool sfuo_IsPrepEnd(SFD sfd);
static Sint32 sfuo_OutputServer(SFD sfd);
static void sfuo_InitInf(SFD sfd, SFUO *uo, Sint32 uobuf);
static void sfuo_InitUoch(SFUO_CH *ch);
static void sfuo_SetUoch(SFUO_CH *ch, SJ sj, void (*usrfn)(SFD sfd, Sint32 chno),
                         void (*sysfn)(void *obj, Sint32 chno), void *sysobj);

/* Private packets of the channel go into the joint from now on; fn is called after each of them.
 * Error 0xFF000602 when the handle has no user output. */
Sint32 SFD_SetUsrSj(SFD sfd, Sint32 chno, SJ sj, void (*fn)(SFD sfd, Sint32 chno)) {
    SFUO *uo;
    Sint32 uobuf;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000191);
    }
    uobuf = sfd->tr[SFUO_TR].bufin;
    uo = sfd->tr[SFUO_TR].hn;
    if (uobuf == SFD_BUF_NUM) {
        return SFLIB_SetErr(sfd, 0xFF000602);
    }
    sfuo_SetUoch(&uo->ch[chno], sj, fn, NULL, NULL);
    SFBUF_SetUoch(sfd, uobuf, chno, &uo->ch[chno]);
    return 0;
}

static Sint32 SFUO_Init(void) {
    return 0;
}

static Sint32 SFUO_Finish(void) {
    return 0;
}

static Sint32 SFUO_ExecServer(SFD sfd) {
    Sint32 ret;

    sfuo_ChkTermFlg(sfd);
    ret = sfuo_OutputServer(sfd);
    sfuo_ChkPrepFlg(sfd);
    return ret;
}

/* The driver has ended when the buffer has. (PS2 0x1BA870) */
static void sfuo_ChkTermFlg(SFD sfd) {
    if (SFTRN_GetTermFlg(sfd, SFUO_TR) != 1 && SFBUF_GetTermFlg(sfd, sfd->tr[SFUO_TR].bufin) == 1 &&
        sfuo_IsTerm(sfd)) {
        SFTRN_SetTermFlg(sfd, SFUO_TR, 1);
    }
}

/* (PS2 0x1BA8F0) */
static Bool sfuo_IsTerm(SFD sfd) {
    return TRUE;
}

/* The driver is prepared when the buffer is. (PS2 0x1BA8F8) */
static void sfuo_ChkPrepFlg(SFD sfd) {
    if (SFTRN_GetPrepFlg(sfd, SFUO_TR) != 1 && SFBUF_GetPrepFlg(sfd, sfd->tr[SFUO_TR].bufin) == 1 &&
        sfuo_IsPrepEnd(sfd)) {
        SFTRN_SetPrepFlg(sfd, SFUO_TR, 1);
    }
}

/* (PS2 0x1BA978) */
static Bool sfuo_IsPrepEnd(SFD sfd) {
    return TRUE;
}

/* (PS2 0x1BA980) */
static Sint32 sfuo_OutputServer(SFD sfd) {
    return 0;
}

static Sint32 SFUO_Create(SFD sfd) {
    Sint32 uobuf;

    sfd->tr[SFUO_TR].hn = &sfd->uo_tbl;
    uobuf = sfd->tr[SFUO_TR].bufin;
    sfuo_InitInf(sfd, &sfd->uo_tbl, uobuf);
    return 0;
}

/* (PS2 0x1BA9B8) */
static void sfuo_InitInf(SFD sfd, SFUO *uo, Sint32 uobuf) {
    Sint32 i;

    uo->nch = 0;
    for (i = 0; i < 3; i++) {
        sfuo_InitUoch(&uo->ch[i]);
        SFBUF_SetUoch(sfd, uobuf, i, &uo->ch[i]);
    }
}

/* (PS2 0x1BAA30) */
static void sfuo_InitUoch(SFUO_CH *ch) {
    sfuo_SetUoch(ch, NULL, NULL, NULL, NULL);
}

/* (PS2 0x1BAA58) */
static void sfuo_SetUoch(SFUO_CH *ch, SJ sj, void (*usrfn)(SFD sfd, Sint32 chno),
                         void (*sysfn)(void *obj, Sint32 chno), void *sysobj) {
    ch->sj = sj;
    ch->usrfn = usrfn;
    ch->sysfn = sysfn;
    ch->sysobj = sysobj;
}

static Sint32 SFUO_Destroy(void) {
    return 0;
}

static Sint32 SFUO_Standby(void) {
    return 0;
}

static Sint32 SFUO_Start(void) {
    return 0;
}

static Sint32 SFUO_Stop(void) {
    return 0;
}

static Sint32 SFUO_Pause(void) {
    return 0;
}

/* Not supported: error 0xFF000601. */
static Sint32 SFUO_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000601);
}

/* Not supported: error 0xFF000601. */
static Sint32 SFUO_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000601);
}

/* Not supported: error 0xFF000601. */
static Sint32 SFUO_GetRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000601);
}

/* Not supported: error 0xFF000601. */
static Sint32 SFUO_AddRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000601);
}

/* No seek (0). */
static Sint32 SFUO_Seek(void) {
    return 0;
}

const SFD_TR_IF SFD_tr_uo = {{
    SFUO_Init,
    SFUO_Finish,
    SFUO_ExecServer,
    SFUO_Create,
    SFUO_Destroy,
    SFUO_Standby,
    SFUO_Start,
    SFUO_Stop,
    SFUO_Pause,
    SFUO_GetWrite,
    SFUO_AddWrite,
    SFUO_GetRead,
    SFUO_AddRead,
    SFUO_Seek,
}};
