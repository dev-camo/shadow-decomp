/* Sofdec seek support: total time / byte rate estimation from the stream headers and the values
 * the user supplies (SFD_SetFileSize / SFD_SetTotTime / SFD_SetByteRate).
 *
 * Source from the RE4 GameCube decompilation with this game's SFD_OBJ layout.
 *
 * sfsee_UpdateEByteRate, sfsee_GetInSjReadTot and sfsee_ExecFinAnaly exist only as inline
 * expansions here. The PlayStation 2 release (SLUS-21261) has the same Sofdec version compiled
 * without automatic inlining and keeps them as functions of their own; "PS2" at the end of a
 * comment gives the address there. Their names are from an unstripped PS2 binary of Sonic Heroes.
 * That game has an older version of this file with these functions in the same order.
 */
#include "CRI/sfd.h"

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

/* Requested seek position (sectors) into the seek work; ignored without a seek work. */
Sint32 SFD_SetSeekPos(SFD sfd, Sint32 pos) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF00015C);
    }
    wk = sfd->see.wk;
    if (wk == 0) {
        return 0;
    }
    wk->seekpos = pos;
    return 0;
}

/* User-supplied byte rate for seeking; refreshes the rate estimate. */
Sint32 SFD_SetByteRate(SFD sfd, Sint32 rate) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF00015B);
    }
    wk = sfd->see.wk;
    if (wk == 0) {
        return 0;
    }
    wk->byterate = rate;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* User-supplied total time (count/unit); refreshes the rate estimate. */
Sint32 SFD_SetTotTime(SFD sfd, Sint32 tottime, Sint32 tunit) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF00015A);
    }
    wk = sfd->see.wk;
    if (wk == 0) {
        return 0;
    }
    wk->tottime = tottime;
    wk->tunit = tunit;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* User-supplied file size in bytes; refreshes the rate estimate. */
Sint32 SFD_SetFileSize(SFD sfd, Sint32 fsize) {
    SFSEE_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF000159);
    }
    wk = sfd->see.wk;
    if (wk == 0) {
        return 0;
    }
    wk->fsize = fsize;
    sfsee_UpdateEByteRate(sfd);
    return 0;
}

/* Sets the byte rate of the headers (SFSEE_WORK.hdr_byterate) once every enabled decoder's header
 * is analysed: with a system stream (driver 1) its own, else that of the video or the audio;
 * sfsee_UpdateEByteRate falls back to it. */
static void sfsee_ExecHeadAnaly(SFD sfd) {
    SFSEE_WORK *wk;
    Sint32 use_audio;
    Sint32 use_video;
    Sint32 wait;
    Sint32 use_system;
    Sint32 fsize;
    Sint32 rate;
    Sint32 byterate;
    Sint32 fixflg;

    wk = sfd->see.wk;
    if (wk->analyzed != 0) {
        return;
    }
    if (SFTRN_IsSetup(sfd, SFADXT_TR) != 0 && SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 1) {
        use_audio = 1;
        if (wk->aud.analyzed == 0) {
            wait = 1;
        } else {
            wait = 0;
        }
    } else {
        use_audio = 0;
        wait = 0;
    }
    if (wait != 0) {
        return;
    }
    if (SFTRN_IsSetup(sfd, SFMPV_TR) != 0 && SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 1) {
        use_video = 1;
        if (wk->vid.analyzed == 0) {
            wait = 1;
        } else {
            wait = 0;
        }
    } else {
        use_video = 0;
        wait = 0;
    }
    if (wait != 0) {
        return;
    }
    use_system = (SFTRN_IsSetup(sfd, 1) != 0);
    if (use_system) {
        wk->shdr.analyzed = 1;
        if (wk->fhd.valid != 0 && wk->fhd.byterate > 0) {
            fsize = wk->fsize;
            rate = wk->fhd.maxplylen_vid;
            if (fsize > 0 && rate > 0) {
                byterate = UTY_MulDiv(fsize, 1000, rate);
            } else {
                byterate = wk->fhd.byterate;
            }
        } else if (wk->fhd.valid != 0 && SFHDS_GetMuxVerNum(sfd) < 108) {
            byterate = (wk->shdr.byterate * 2048) / 2018;
        } else {
            byterate = wk->shdr.byterate;
        }
        fixflg = wk->shdr.fixflg;
    } else if (use_video != 0) {
        byterate = wk->vid.byterate;
        fixflg = wk->vid.fixflg;
    } else if (use_audio != 0) {
        byterate = wk->aud.byterate;
        fixflg = wk->aud.fixflg;
    } else {
        return;
    }
    wk->hdr_byterate = byterate;
    wk->hdr_fixflg = fixflg;
    wk->analyzed = 1;
    sfsee_UpdateEByteRate(sfd);
}

/* end position of the input stream (-1 while unknown) (PS2 0x1B6E00) */
static Sint32 sfsee_GetInSjReadTot(SFD sfd) {
    SFD_TR *tr;
    SFD_TR *out;
    Sint32 v;

    tr = sfd->tr;
    out = &tr[sfd->buf[tr[0].bufout].out_tr];
    v = out->endpos;
    if (v >= 0) {
        return v;
    }
    return -1;
}

/* Estimates the file size and the total time once the input driver knows them. (PS2 0x1B6D10, which
 * gets only the handle) */
static void sfsee_ExecFinAnaly(SFD sfd, SFSEE_HN *see) {
    Sint32 upd;
    Sint32 pos;
    Sint32 endpos;
    SFSEE_WORK *wk;
    SFSEE_REQ *req;

    wk = see->wk;
    req = &see->req;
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
        if (SFD_TIM(sfd)->tot.val > 0) {
            wk->tot_est = SFD_TIM(sfd)->tot.val;
            upd = 1;
            wk->tunit_est = SFD_TIM(sfd)->tot.unit;
        }
    }
    if (upd != 0) {
        sfsee_UpdateEByteRate(sfd);
    }
}

void SFSEE_ExecServer(SFD sfd) {
    SFSEE_HN *see;

    see = &sfd->see;
    if (see->wk == 0) {
        return;
    }
    sfsee_ExecHeadAnaly(sfd);
    sfsee_ExecFinAnaly(sfd, see);
}

/* Records which of video/audio actually play (set once from sfply_StatPrep) for the seek
 * estimate. */
void SFSEE_FixAvPlay(SFD sfd, Sint32 vplay, Sint32 aplay) {
    SFSEE_WORK *wk;

    wk = sfd->see.wk;
    if (wk == 0) {
        return;
    }
    if (wk->vplay < 0) {
        wk->vplay = vplay;
    }
    if (wk->aplay < 0) {
        wk->aplay = aplay;
    }
}

/* Attaches the user's seek work (SFSEE_WORK) to the handle; no seek work exists in this game. */
Sint32 SFD_EntrySeek(SFD sfd, SFSEE_WORK *wk) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF000151);
    }
    sfd->see.wk = wk;
    return 0;
}

/* No seek work, no request (pos -3). */
void SFSEE_InitHn(SFSEE_HN *see) {
    see->wk = 0;
    see->req.x00 = 0;
    see->req.pos = -3;
    see->req.unit = 1;
}
