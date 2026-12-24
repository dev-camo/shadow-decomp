/* CRI Sofdec (sfd_pl2.c): speed, standby and pause. The user or the player itself, while its
 * buffers fill, can pause a movie. The pause stops the clock and the sound. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"

static Sint32 sfpl2_PauseExec(SFD sfd, Sint32 sw);
static Sint32 sfpl2_TrPause(SFD sfd, Sint32 sw);

/* Returns the pause switch. Named by the error its only caller prints for any value other than
 * 0 or 1: "Invalid value of SFD_GetPaStat". */
Sint32 SFD_GetPaStat(SFD sfd) {
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF000141);
        return 0;
    }
    return sfd->pause_sw;
}

/* Public pause (mwPlyPause): sw 1 pauses (or re-pauses), 0 resumes; flags a state change. */
Sint32 SFD_Pause(SFD sfd, Sint32 sw) {
    Sint32 psw;
    Sint32 mode;
    Sint32 ret;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000142);
    }
    psw = sfd->pause_sw;
    if (sw == 0) {
        if (psw == 0) {
            return 0;
        }
        mode = 0;
    } else if (psw == 0) {
        mode = 1;
    } else {
        mode = 2;
    }
    sfd->pause_sw = sw;
    ret = SFPL2_Pause(sfd, mode);
    sfd->chg_flg = 1;
    return ret;
}

/* Nested pause: 1 pauses on the first request, 0 resumes when the count returns to 0, 2 re-applies
 * the pause to a playing handle. Used by both the user pause and the buffering pause. */
Sint32 SFPL2_Pause(SFD sfd, Sint32 sw) {
    Sint32 ret;

    ret = 0;
    switch (sw) {
    case 2:
        if (sfd->stat == SFD_STAT_PLAYING) {
            ret = sfpl2_PauseExec(sfd, 2);
        }
        break;
    case 1:
        if (sfd->pause_cnt++ == 0) {
            ret = sfpl2_PauseExec(sfd, 1);
        }
        break;
    case 0:
        if (--sfd->pause_cnt == 0) {
            ret = sfpl2_PauseExec(sfd, 0);
        }
        break;
    }
    return ret;
}

/* Pauses or resumes the clock and the sound, if a start or standby is requested. sw: 1 pauses, 2
 * pauses again while playing, 0 resumes. (PS2 0x1B3720) */
static Sint32 sfpl2_PauseExec(SFD sfd, Sint32 sw) {
    if (sfd->req != SFD_REQ_STBY && sfd->req != SFD_REQ_START) {
        return 0;
    }
    SFTIM_Pause(sfd, sw);
    return sfpl2_TrPause(sfd, sw);
}

/* (PS2 0x1B3788) */
static Sint32 sfpl2_TrPause(SFD sfd, Sint32 sw) {
    Sint32 ret;
    Sint32 err;

    err = SFTRN_CallTrtTrif(sfd, SFAOAP_TR, SFD_TR_PAUSE, sw, 0);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

/* Public standby request. */
Sint32 SFD_Standby(SFD sfd) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000143);
    }
    SFPL2_Standby(sfd);
    return 0;
}

/* Requests standby (req 3): prepare and buffer but do not start. */
Sint32 SFPL2_Standby(SFD sfd) {
    sfd->req = SFD_REQ_STBY;
    return 0;
}

/* Playback speed in 1/1000 (1000 = normal) to the clock and the audio output. */
Sint32 SFD_SetSpeed(SFD sfd, Sint32 speed) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000144);
    }
    SFTIM_SetSpeed(sfd, speed);
    SFAOAP_SetSpeed(sfd, speed);
    return 0;
}
