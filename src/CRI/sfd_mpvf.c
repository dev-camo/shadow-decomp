/* CRI Sofdec (sfd_mpvf.c): the pool of decoded frames: which are ready for the output, which the
 * decoder still needs as a reference, and which are free. */
#include <stddef.h>

#include "CRI/sfd.h"

#define SFMPVF_MPV(sfd) ((SFMPV_WORK *)(sfd)->tr[SFMPV_TR].hn)

static Sint32 sfmpvf_GetNumFrmReady(SFD sfd);
static SFMPV_FRM *sfmpvf_ReferNextFrmReady(SFD sfd);
static void sfmpvf_SearchStbyFrm(SFD sfd, SFMPV_FRM **frm1, SFMPV_FRM **frm2);
static Bool sfmpvf_IsChkFirst(SFMPV_FRM *first, SFMPV_FRM *frm);

SFMPV_FRM *SFMPVF_SearchFrmObj(SFD sfd, SFD_VFRM_INF *inf) {
    Sint32 i;
    SFMPV_FRM *frm;
    SFD_VFRM *vf;

    frm = SFMPVF_MPV(sfd)->frm;
    vf = sfd->vfrm;
    for (i = 0; i < SFD_VFRM_NUM; i++, vf++) {
        if (&vf->inf == inf) {
            return &frm[i];
        }
    }
    return NULL;
}

/* The frame that was handed out with the given id. The name is inferred. (PS2 0x1B16E8) */
SFMPV_FRM *SFMPVF_SearchFrmObjFromId(SFD sfd, Sint32 frmid) {
    Sint32 i;
    SFMPV_FRM *frm;

    frm = SFMPVF_MPV(sfd)->frm;
    for (i = 0; i < SFD_VFRM_NUM; i++, frm++) {
        if (frm->frmid == frmid) {
            return frm;
        }
    }
    return NULL;
}

/* The SFD_VFRM slot paired with frame object `frm` (same index). */
SFD_VFRM *SFMPVF_SearchVfrmData(SFD sfd, SFMPV_FRM *frm) {
    Sint32 i;
    SFMPV_WORK *mpv;
    SFMPV_FRM *p;

    mpv = SFMPVF_MPV(sfd);
    p = mpv->frm;
    for (i = 0; i < mpv->nfrm; i++, p++) {
        if (p == frm) {
            return &sfd->vfrm[i];
        }
    }
    return NULL;
}

/* Marks the decoder terminated. */
void SFMPVF_TermDec(SFD sfd) {
    SFMPVF_MPV(sfd)->termflg = 1;
}

/* The video decoder reached the end of the stream. */
Sint32 SFMPVF_IsTermDec(SFD sfd) {
    return SFMPVF_MPV(sfd)->termflg;
}

/* GOP state flag (0 after a decode; nonzero while a GOP boundary holds back the last frame). */
void SFMPVF_SetGopStat(SFD sfd, Sint32 stat) {
    SFMPVF_MPV(sfd)->gopstat = stat;
}

/* Decoded frames waiting for display (STBY or REF); -1 when the decoder terminated and none are
 * left. */
Sint32 SFMPVF_GetNumFrm(SFD sfd) {
    SFMPV_WORK *mpv;
    SFMPV_FRM *frm;
    Sint32 i;
    Sint32 n;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    mpv = SFMPVF_MPV(sfd);
    n = 0;
    frm = mpv->frm;
    for (i = 0; i < mpv->nfrm; i++, frm++) {
        if ((frm->stat == SFMPV_FRM_STBY || frm->stat == SFMPV_FRM_REF) && frm->frmid == -1) {
            n++;
        }
    }
    if (mpv->termflg == 1 && n == 0) {
        n = -1;
    }
    SFLIB_UnlockCs(&cs);
    return n;
}

/* Takes the first FREE, unlocked frame of the pool (state ALLOC) for the picture about to be
 * decoded; NULL when there is none. */
SFMPV_FRM *SFMPVF_AllocFrm(SFD sfd) {
    SFMPV_FRM *frm;
    Sint32 i;
    SFMPV_WORK *mpv;
    Sint32 nfrm;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    mpv = SFMPVF_MPV(sfd);
    i = 0;
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    for (; i < nfrm; i++, frm++) {
        if (frm->stat == SFMPV_FRM_FREE && frm->lock == 0) {
            frm->stat = SFMPV_FRM_ALLOC;
            break;
        }
    }
    if (i == nfrm) {
        frm = NULL;
    }
    SFLIB_UnlockCs(&cs);
    return frm;
}

/* Returns a frame buffer to the pool. */
void SFMPVF_FreeFrm(SFMPV_FRM *frm) {
    if (frm == NULL) {
        return;
    }
    frm->stat = SFMPV_FRM_FREE;
}

/* Marks a decoded frame as waiting for display (STBY). */
void SFMPVF_StbyFrm(SFMPV_FRM *frm) {
    if (frm == NULL) {
        return;
    }
    frm->stat = SFMPV_FRM_STBY;
}

/* Marks a decoded I/P frame as reference + waiting for display (REF). */
void SFMPVF_RefStbyFrm(SFMPV_FRM *frm) {
    if (frm == NULL) {
        return;
    }
    frm->stat = SFMPV_FRM_REF;
}

/* The application released a displayed frame: REF -> DRAWN (still a reference), else FREE. */
void SFMPVF_EndDrawFrm(SFMPV_FRM *frm) {
    if (frm == NULL) {
        return;
    }
    if (frm->stat == SFMPV_FRM_REF) {
        frm->stat = SFMPV_FRM_DRAWN;
    } else {
        frm->stat = SFMPV_FRM_FREE;
    }
    frm->frmid = -1;
}

/* A frame stops being a reference: REF -> STBY (still to display), anything else -> FREE. */
void SFMPVF_EndRefFrm(SFMPV_FRM *frm) {
    if (frm == NULL) {
        return;
    }
    if (frm->stat == SFMPV_FRM_REF) {
        frm->stat = SFMPV_FRM_STBY;
    } else {
        frm->stat = SFMPV_FRM_FREE;
    }
}

/* Returns the earliest standby or reference frame not yet handed out (frmid == -1), or NULL when it
 * is the only one while the stream is not terminated and gopstat is 0. */
SFMPV_FRM *SFMPVF_HoldFrm(SFD sfd) {
    Sint32 nfrm;
    Sint32 n;
    SFMPV_FRM *frm;
    SFMPV_WORK *mpv;
    SFMPV_FRM *hold;
    Sint32 i;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    mpv = SFMPVF_MPV(sfd);
    hold = NULL;
    n = 0;
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    for (i = 0; i < nfrm; i++, frm++) {
        if ((frm->stat == SFMPV_FRM_STBY || frm->stat == SFMPV_FRM_REF) && frm->frmid == -1) {
            n++;
            if (sfmpvf_IsChkFirst(hold, frm)) {
                hold = frm;
            }
        }
    }
    if (n == 1 && mpv->termflg == 0 && mpv->gopstat == 0) {
        hold = NULL;
    }
    SFLIB_UnlockCs(&cs);
    return hold;
}

/* The user data of the picture after the one being shown, when that one is due as well; otherwise
 * *buf is 0. The name is inferred. (PS2 0x1B1A20) */
void SFD_GetNextPicUsr(SFD sfd, void **buf, Sint32 *len) {
    SFMPV_FRM *frm = sfmpvf_ReferNextFrmReady(sfd);

    if (frm != NULL && frm->picusr != NULL) {
        *len = frm->picusr->len;
        *buf = frm->picusr->buf;
    } else {
        *buf = NULL;
        *len = 0;
    }
}

/* The number of frames that are due and have not been handed out. The name is inferred.
 * (PS2 0x1B1A80) */
Sint32 SFD_GetNumRemainFrm(SFD sfd) {
    Sint32 nfrm;

    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF000187);
        return 0;
    }
    nfrm = sfmpvf_GetNumFrmReady(sfd);
    if (sfd->frmaccess == SFD_FRMACCESS_SINGLE && sfd->plyinf.getcnt > sfd->plyinf.relcnt) {
        /* the first of them is the frame that has been handed out */
        if (nfrm > 0) {
            nfrm--;
        }
    }
    return nfrm;
}

/* The number of decoded frames that are due, at most 2: only the two earliest are looked at. The
 * name is inferred. (PS2 0x1B1B10) */
static Sint32 sfmpvf_GetNumFrmReady(SFD sfd) {
    SFMPV_FRM *frm1;
    SFMPV_FRM *frm2;
    Sint32 usetime;
    Sint32 nfrm;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    sfmpvf_SearchStbyFrm(sfd, &frm1, &frm2);
    if (sfd->stat != SFD_STAT_PLAYING) {
        frm2 = NULL;
    }
    usetime = SFSET_GetCond(sfd, SFD_COND_SYNCMODE);
    if (frm1 == NULL) {
        nfrm = 0;
    } else if (usetime != 0 && SFTIM_IsGetFrmTimeTunit(sfd, frm1->ftime, frm1->tunit) == 0) {
        nfrm = 0;
    } else if (frm2 == NULL) {
        nfrm = 1;
    } else if (usetime != 0 && SFTIM_IsGetFrmTimeTunit(sfd, frm2->ftime, frm2->tunit) == 0) {
        nfrm = 1;
    } else {
        nfrm = 2;
    }
    SFLIB_UnlockCs(&cs);
    return nfrm;
}

/* Whether another decoded frame is already due (mwPlyGetCurFrm uses it to skip late frames).
 * (PS2 0x1B1BD8) */
Bool SFD_IsNextFrmReady(SFD sfd) {
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF000183);
        return FALSE;
    }
    return sfmpvf_ReferNextFrmReady(sfd) != NULL;
}

/* While playing: the earliest standby frame after the one being shown, only if its display time has
 * come (unless no clock is used); NULL otherwise. */
static SFMPV_FRM *sfmpvf_ReferNextFrmReady(SFD sfd) {
    SFMPV_FRM *frm1;
    SFMPV_FRM *frm;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    if (sfd->stat != SFD_STAT_PLAYING) {
        frm = NULL;
    } else {
        sfmpvf_SearchStbyFrm(sfd, &frm1, &frm);
        if (frm != NULL) {
            if (SFSET_GetCond(sfd, SFD_COND_SYNCMODE) != SFD_SYNCMODE_NONE) {
                if (SFTIM_IsGetFrmTimeTunit(sfd, frm->ftime, frm->tunit) == 0) {
                    frm = NULL;
                }
            }
        }
    }
    SFLIB_UnlockCs(&cs);
    return frm;
}

/* the two earliest standby/reference frames */
static void sfmpvf_SearchStbyFrm(SFD sfd, SFMPV_FRM **frm1, SFMPV_FRM **frm2) {
    SFMPV_WORK *mpv;
    SFMPV_FRM *frm;
    Sint32 nfrm;
    Sint32 i;
    Sint32 n;

    mpv = SFMPVF_MPV(sfd);
    nfrm = mpv->nfrm;
    frm = mpv->frm;
    *frm1 = NULL;
    *frm2 = NULL;
    n = 0;
    for (i = 0; i < nfrm; i++, frm++) {
        if ((frm->stat == SFMPV_FRM_STBY || frm->stat == SFMPV_FRM_REF) && frm->frmid == -1) {
            n++;
            if (sfmpvf_IsChkFirst(*frm1, frm)) {
                *frm2 = *frm1;
                *frm1 = frm;
            } else if (sfmpvf_IsChkFirst(*frm2, frm)) {
                *frm2 = frm;
            }
        }
    }
    if (mpv->termflg == 0) {
        n--;
    }
    if (n <= 0) {
        *frm1 = NULL;
        *frm2 = NULL;
        return;
    }
    if (n == 1) {
        *frm2 = NULL;
    }
}

/* Whether `frm` is displayed before `first`, the earliest frame found so far (0: none yet). The
 * PlayStation 2 release only compares the display times of the frames. */
static Bool sfmpvf_IsChkFirst(SFMPV_FRM *first, SFMPV_FRM *frm) {
    Bool ret;

    if (first == NULL) {
        ret = TRUE;
    } else if (frm->concat_cnt < first->concat_cnt) {
        ret = TRUE;
    } else if (frm->concat_cnt > first->concat_cnt) {
        ret = FALSE;
    } else if (frm->picatr.nseq < first->picatr.nseq) {
        ret = TRUE;
    } else if (frm->picatr.nseq > first->picatr.nseq) {
        ret = FALSE;
    } else if (frm->picatr.ngop < first->picatr.ngop) {
        ret = TRUE;
    } else if (frm->picatr.ngop > first->picatr.ngop) {
        ret = FALSE;
    } else if (frm->picatr.disp_order < first->picatr.disp_order) {
        ret = TRUE;
    } else {
        ret = FALSE;
    }
    return ret;
}

/* The id for a frame that is handed out: counts up, and back to 0 after an overflow. The name is
 * inferred. (PS2 0x1B1DF8) */
Sint32 SFMPVF_GetNewFrmId(SFD sfd) {
    Sint32 frmid = sfd->next_frmid++;

    if (sfd->next_frmid < 0) {
        sfd->next_frmid = 0;
    }
    return frmid;
}
