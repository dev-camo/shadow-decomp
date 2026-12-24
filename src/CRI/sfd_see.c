/* CRI Sofdec (sfd_see.c): the length of a movie and its bytes per second, from the headers of the
 * stream and from what the user has set (SFD_SetFileSize, SFD_SetTotTime, SFD_SetByteRate). */
#include <stddef.h>

#include "CRI/sfd.h"

static void sfsee_ExecHeadAnaly(SFD sfd);
static Bool sfsee_IsAudioAnalyzing(SFD sfd, SFSEE_AHDR *ahdr, Bool *use);
static Bool sfsee_IsVideoAnalyzing(SFD sfd, SFSEE_VHDR *vhdr, Bool *use);
static Bool sfsee_IsMpsStream(SFD sfd);
static void sfsee_ExecFinAnaly(SFD sfd, SFSEE_HN *see);
static Sint32 sfsee_GetInSjReadTot(SFD sfd);
static void sfsee_UpdateEByteRate(SFD sfd);

/* No seek work, no request (pos -3). */
void SFSEE_InitHn(SFSEE_HN *see) {
    see->wk = NULL;
    see->req.x00 = 0;
    see->req.pos = -3;
    see->req.unit = 1;
}

/* Attaches the user's seek work (SFSEE_WORK) to the handle; no seek work exists in this game. */
Sint32 SFD_EntrySeek(SFD sfd, SFSEE_WORK *wk) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000151);
    }
    sfd->see.wk = wk;
    return 0;
}

/* Records which of video/audio actually play (set once from sfply_StatPrep) for the seek
 * estimate. */
void SFSEE_FixAvPlay(SFD sfd, Sint32 vplay, Sint32 aplay) {
    SFSEE_WORK *wk;

    wk = sfd->see.wk;
    if (wk == NULL) {
        return;
    }
    if (wk->vplay < 0) {
        wk->vplay = vplay;
    }
    if (wk->aplay < 0) {
        wk->aplay = aplay;
    }
}

void SFSEE_ExecServer(SFD sfd) {
    SFSEE_HN *see;

    see = &sfd->see;
    if (see->wk == NULL) {
        return;
    }
    sfsee_ExecHeadAnaly(sfd);
    sfsee_ExecFinAnaly(sfd, see);
}

/* Sets the byte rate from the headers as soon as those of all streams that play are analysed. */
static void sfsee_ExecHeadAnaly(SFD sfd) {
    SFSEE_WORK *wk;
    SFSEE_SHDR *shdr;
    SFSEE_VHDR *vid;
    SFSEE_AHDR *aud;
    Bool use_audio;
    Bool use_video;
    Sint32 fsize;
    Sint32 rate;
    Sint32 byterate;
    Sint32 fixflg;

    wk = sfd->see.wk;
    if (wk->analyzed != 0) {
        return;
    }
    shdr = &wk->shdr;
    vid = &wk->vid;
    aud = &wk->aud;
    if (sfsee_IsAudioAnalyzing(sfd, aud, &use_audio)) {
        return;
    }
    if (sfsee_IsVideoAnalyzing(sfd, vid, &use_video)) {
        return;
    }
    if (sfsee_IsMpsStream(sfd)) {
        shdr->analyzed = 1;
        if (wk->fhd.valid != 0 && wk->fhd.byterate > 0) {
            fsize = wk->fsize;
            rate = wk->fhd.sys.maxplylen_vid;
            if (fsize > 0 && rate > 0) {
                byterate = UTY_MulDiv(fsize, 1000, rate);
            } else {
                byterate = wk->fhd.byterate;
            }
        } else if (wk->fhd.valid != 0 && SFHDS_GetMuxVerNum(sfd) < 108) {
            byterate = (shdr->byterate * 2048) / 2018;
        } else {
            byterate = shdr->byterate;
        }
        fixflg = shdr->fixflg;
    } else if (use_video) {
        byterate = vid->byterate;
        fixflg = vid->fixflg;
    } else if (use_audio) {
        byterate = aud->byterate;
        fixflg = aud->fixflg;
    } else {
        return;
    }
    wk->hdr_byterate = byterate;
    wk->hdr_fixflg = fixflg;
    wk->analyzed = 1;
    sfsee_UpdateEByteRate(sfd);
}

/* Tells whether the audio plays, and returns TRUE as long as its header is not analysed.
 * (PS2 0x1B6618) */
static Bool sfsee_IsAudioAnalyzing(SFD sfd, SFSEE_AHDR *ahdr, Bool *use) {
    if (SFTRN_IsSetup(sfd, SFADXT_TR) && SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 1) {
        *use = TRUE;
        if (ahdr->analyzed == 0) {
            return TRUE;
        }
        return FALSE;
    }
    *use = FALSE;
    return FALSE;
}

/* (PS2 0x1B6698) */
static Bool sfsee_IsVideoAnalyzing(SFD sfd, SFSEE_VHDR *vhdr, Bool *use) {
    if (SFTRN_IsSetup(sfd, SFMPV_TR) && SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 1) {
        *use = TRUE;
        if (vhdr->analyzed == 0) {
            return TRUE;
        }
        return FALSE;
    }
    *use = FALSE;
    return FALSE;
}

/* (PS2 0x1B6718) */
static Bool sfsee_IsMpsStream(SFD sfd) {
    if (SFTRN_IsSetup(sfd, SFMPS_TR)) {
        return TRUE;
    }
    return FALSE;
}

/* User-supplied file size in bytes; refreshes the rate estimate. */
Sint32 SFD_SetFileSize(SFD sfd, Sint32 fsize) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000159);
    }
    wk = sfd->see.wk;
    if (wk == NULL) {
        return 0;
    }
    wk->fsize = fsize;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* User-supplied total time (count/unit); refreshes the rate estimate. */
Sint32 SFD_SetTotTime(SFD sfd, Sint32 tottime, Sint32 tunit) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF00015A);
    }
    wk = sfd->see.wk;
    if (wk == NULL) {
        return 0;
    }
    wk->tottime = tottime;
    wk->tunit = tunit;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* User-supplied byte rate for seeking; refreshes the rate estimate. */
Sint32 SFD_SetByteRate(SFD sfd, Sint32 rate) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF00015B);
    }
    wk = sfd->see.wk;
    if (wk == NULL) {
        return 0;
    }
    wk->byterate = rate;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* Requested seek position (sectors) into the seek work; ignored without a seek work. */
Sint32 SFD_SetSeekPos(SFD sfd, Sint32 pos) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF00015C);
    }
    wk = sfd->see.wk;
    if (wk == NULL) {
        return 0;
    }
    wk->seekpos = pos;
    return 0;
}

/* Estimates the file size and the total time once the input driver knows them. (PS2 0x1B6D10) */
static void sfsee_ExecFinAnaly(SFD sfd, SFSEE_HN *see) {
    Sint32 upd;
    Sint32 pos;
    Sint32 endpos;
    SFSEE_WORK *wk;
    SFSEE_REQ *req;
    SFTIM_TTU *tot;

    wk = see->wk;
    req = &see->req;
    tot = &SFD_TIM(sfd)->tot;
    if (SFCON_IsEndcodeSkip(sfd) != 0) {
        return;
    }
    upd = 0;
    if (wk->fsize_est <= 0) {
        if (req->pos == -3) {
            pos = 0;
        } else {
            pos = wk->seekpos;
        }
        if (pos >= 0) {
            endpos = sfsee_GetInSjReadTot(sfd);
            if (endpos != -1) {
                wk->fsize_est = pos + endpos;
                upd = 1;
            }
        }
    }
    if (wk->tot_est <= 0) {
        if (tot->val > 0) {
            wk->tot_est = tot->val;
            upd = 1;
            wk->tunit_est = tot->unit;
        }
    }
    if (upd != 0) {
        sfsee_UpdateEByteRate(sfd);
    }
}

/* end position of the input stream (-1 while unknown) (PS2 0x1B6E00) */
static Sint32 sfsee_GetInSjReadTot(SFD sfd) {
    SFD_TR *tr;
    SFD_TR *out;
    Sint32 v;

    tr = sfd->tr;
    out = &tr[sfd->buf[tr[SFMEM_TR].bufout[0]].out_tr];
    v = out->endpos;
    if (v >= 0) {
        return v;
    }
    return -1;
}

/* refresh the byte-rate estimate from whatever is known (PS2 0x1B6E48) */
static void sfsee_UpdateEByteRate(SFD sfd) {
    SFSEE_WORK *wk;
    Sint32 fsize;
    Sint32 tottime;
    Sint32 tunit;

    wk = sfd->see.wk;
    if (wk->byterate > 0) {
        wk->rate = wk->byterate;
        return;
    }
    fsize = wk->fsize;
    tottime = wk->tottime;
    tunit = wk->tunit;
    if (fsize > 0 && tottime > 0) {
        wk->rate = UTY_MulDiv(fsize, tunit, tottime);
        return;
    }
    if (wk->hdr_byterate > 0) {
        wk->rate = wk->hdr_byterate;
        return;
    }
    if (fsize <= 0) {
        fsize = wk->fsize_est;
    }
    if (tottime <= 0) {
        tottime = wk->tot_est;
        tunit = wk->tunit_est;
    }
    if (fsize > 0 && tottime > 0) {
        wk->rate = UTY_MulDiv(fsize, tunit, tottime);
        return;
    }
    wk->rate = wk->hdr_byterate;
}
