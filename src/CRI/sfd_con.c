/* CRI Sofdec (sfd_con.c): several files that are played as one movie (SFD_SetConcatPlay). The end
 * codes are skipped, the length of the finished files is added to the clock, and a queue of 32
 * entries passes the number of samples in each file from the driver for the sound to the one for
 * the video. This game does not use it. */
#include <stddef.h>

#include "CRI/sfd.h"

/* Enables concatenated play: the streams continue across end codes (linked file playback,
 * mwPlyLinkStm). */
Sint32 SFD_SetConcatPlay(SFD sfd) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000161);
    }
    SFSET_SetCond(sfd, SFD_COND_CONCAT, 1);
    return 0;
}

/* Concatenated play is on (SFD_COND_CONCAT). */
Sint32 SFCON_IsEndcodeSkip(SFD sfd) {
    return SFSET_GetCond(sfd, SFD_COND_CONCAT) != 0;
}

/* Concatenated play or SFD_COND_SYSTEM_ENDCODE_SKIP: a program end code does not end the demux. */
Sint32 SFCON_IsSystemEndcodeSkip(SFD sfd) {
    if (SFSET_GetCond(sfd, SFD_COND_CONCAT) != 0 ||
        SFSET_GetCond(sfd, SFD_COND_SYSTEM_ENDCODE_SKIP) != 0) {
        return 1;
    }
    return 0;
}

/* Concatenated play (SFD_COND_CONCAT) or SFD_COND_VIDEO_ENDCODE_SKIP: a sequence end code does not
 * end the video. */
Sint32 SFCON_IsVideoEndcodeSkip(SFD sfd) {
    if (SFSET_GetCond(sfd, SFD_COND_CONCAT) != 0 ||
        SFSET_GetCond(sfd, SFD_COND_VIDEO_ENDCODE_SKIP) != 0) {
        return 1;
    }
    return 0;
}

/* Adds a finished file's duration to the accumulated concatenation time and records it in the
 * per-file ring (the clock adds it to the next file's timestamps). */
void SFCON_UpdateConcatTime(SFD sfd, Sint32 t) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cs;
    Sint32 idx;

    SFLIB_LockCs(&cs);
    tim->ctime += t;
    idx = tim->ctime_idx;
    idx++;
    tim->ctime_que[idx % SFCON_QUE_NUM] = tim->ctime;
    tim->ctime_idx = idx;
    SFLIB_UnlockCs(&cs);
}

/* Pushes a file's total sample count onto the 32-entry queue (from the audio driver, sfd_adxt.c,
 * at each concatenated file); 0 when full. */
Sint32 SFCON_WriteTotSmplQue(SFD sfd, Sint32 val, Sint32 sfreq) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cs;
    Sint32 ret;

    SFLIB_LockCs(&cs);
    if (tim->que_wr - tim->que_rd >= SFCON_QUE_NUM) {
        ret = 0;
    } else {
        tim->tot_sfreq = sfreq;
        ret = 1;
        tim->tot_que[tim->que_wr % SFCON_QUE_NUM] = val;
        tim->que_wr++;
    }
    SFLIB_UnlockCs(&cs);
    return ret;
}

/* Pops the next total-sample entry of the concatenation queue (the video driver, sfmpv_Concat,
 * reads the sample count of each concatenated file); *val = -1 and 0 when empty. */
Sint32 SFCON_ReadTotSmplQue(SFD sfd, Sint32 *val, Sint32 *sfreq) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cs;
    Sint32 ret;

    SFLIB_LockCs(&cs);
    if (tim->que_wr - tim->que_rd <= 0) {
        *val = -1;
        ret = 0;
    } else {
        *sfreq = tim->tot_sfreq;
        ret = 1;
        *val = tim->tot_que[tim->que_rd % SFCON_QUE_NUM];
        tim->que_rd++;
    }
    SFLIB_UnlockCs(&cs);
    return ret;
}
