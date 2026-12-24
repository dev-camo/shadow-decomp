/* CRI Sofdec MW player (mwsfdset.c): settings and values of a player.
 *
 * The PlayStation 2 release has about sixty more functions in this file. The linker drops the
 * messages of this file together with the functions, so this game only shows that a function behind
 * mwPlyGetOutVol calls mwPlyGetSfdHn: the compiler wrote that function's message first. */
#include <stddef.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/mwstm.h"

/* The decoder's handle, NULL for an invalid player handle. (PS2 0x19EFF8) */
void *mwPlyGetSfdHn(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122640: mwPlyGetSfdHn: handle is invalid.");
        return NULL;
    }
    return obj->sfd;
}

/* Sets a condition of the player's decoder, without a handle the default for all.
 * (PS2 0x19F4B8) */
void MWSFD_SetCond(MWPLY_OBJ *mwply, Sint32 id, Sint32 val) {
    SFD_SetCond((mwply != NULL) ? mwply->sfd : NULL, id, val);
}

/* The stream controller and the load scheduler load when the joint has less than min bytes; the
 * stream controller loads no more than max bytes at once. (PS2 0x19F518) */
void MWSFD_SetFlowLimit(MWPLY_OBJ *mwply, Sint32 min, Sint32 max) {
    MWSTM_SetFlowLimit(mwply->stm, min, max);
    MWSFLSC_SetFlowLimit(mwply, min);
}

/* Whether the handle is in use. (PS2 0x19F5C0) */
Bool MWSFD_IsEnableHndl(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (obj == NULL) {
        return FALSE;
    }
    return obj->used;
}

/* State of the player: stop, prep, playing, play end or error; while the player thinks it is
 * playing the SFD state decides (playing or play end: playing, negative: error, otherwise still
 * preparing). (PS2 0x19F668) */
MwsfdStat mwPlyGetStat(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 stat;
    Sint32 sfdstat;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFLIB_SetErrCode(-0xC);
        MWSFSVM_Error("W2004 mwPlyGetStat: handle is invalid");
        return MWSFD_STAT_STOP;
    }
    stat = obj->stat;
    if (stat == MWSFD_STAT_PLAYING) {
        sfdstat = SFD_GetHnStat(obj->sfd);
        if (sfdstat == SFD_STAT_PLAYING || sfdstat == SFD_STAT_PLAYEND) {
            return MWSFD_STAT_PLAYING;
        }
        if (sfdstat < 0) {
            return MWSFD_STAT_ERROR;
        }
        return MWSFD_STAT_PREP;
    }
    return stat;
}

/* Sets the volume of the main and the side audio stream in 1/10 dB. (PS2 0x19FB90) */
void mwPlySetOutVol(MWPLY mwply, Sint32 vol) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122605 mwPlySetOutVol: handle is invalid.");
        return;
    }
    MWSFRNA_SetOutVol(obj, vol);
    MWSST_SetOutVol(&obj->sst, vol);
}

/* The volume of the main audio stream, or the side stream's when the main one has 0 dB.
 * (PS2 0x19FC00) */
Sint32 mwPlyGetOutVol(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 vol;
    Sint32 sstvol;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122606 mwPlyGetOutVol: handle is invalid.");
        return 0;
    }
    if (obj->sfd == NULL) {
        return 0;
    }
    vol = MWSFRNA_GetOutVol(obj);
    sstvol = MWSST_GetOutVol(&obj->sst);
    if (vol == sstvol) {
        return vol;
    }
    if (vol != 0) {
        return vol;
    }
    return sstvol;
}

/* Whether the decoder skips empty B pictures. (PS2 0x19FEC0) */
void mwPlySetEmptyBpicSkip(MWPLY mwply, Bool sw) {
    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122627: mwPlySetEmptyBpicSkip: handle is invalid.");
        return;
    }
    SFD_SetCond(mwPlyGetSfdHn(mwply), SFD_COND_DEC_EMPTY_BPIC, sw != TRUE);
}

/* The stream joint that the decoder reads the file from. (PS2 0x19FF40) */
SJ mwPlyGetInputSj(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122624: mwPlyGetInputSj: handle is invalid.");
        return NULL;
    }
    return obj->file_sj;
}
