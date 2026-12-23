/* CRI Sofdec condition table (sfd_set.c): the 100 Sint32 "conditions" of a handle (cond[] with the
 * defaults cond_def[]) are the decoder's settings and hooks: 5 video on, 6 audio on, 9 sync mode,
 * 15 clock source, 0x19 termination mode, 0x24/0x25 picture hooks, 0x4B/0x4C header callback, ...
 * Also the raw player information copy and the handle state query.
 *
 * Source from the RE4 GameCube decompilation with this game's SFD_OBJ layout.
 *
 * The static functions exist only as inline expansions here. The PlayStation 2 release (SLUS-21261)
 * has the same Sofdec version compiled without automatic inlining and keeps them as functions of
 * their own; "PS2" at the end of a comment gives the address there. Their names are from an
 * unstripped PS2 binary of Sonic Heroes. That game has an older version of this file with these
 * functions in the same order.
 */
#include "CRI/sfd.h"

/* The decoder handle of driver `strm`: the first word of the driver's work (1 -> MPS, 2 -> MPV,
 * 3 -> ADXT handle), 0 when the driver has no work. */
Sint32 SFD_GetTrHn(SFD sfd, Sint32 strm, void **hn) {
    void **trhn;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF000117);
    }
    trhn = sfd->tr[strm].hn;
    if (trhn == 0) {
        *hn = 0;
    } else {
        *hn = *trhn;
    }
    return 0;
}

/* Raw condition read (no handle check). */
Sint32 SFSET_GetCond(SFD sfd, Sint32 id) {
    return sfd->cond[id];
}

/* Condition `id` of the handle, or the library default when sfd is 0. */
Sint32 SFD_GetCond(SFD sfd, Sint32 id, Sint32 *val) {
    if (sfd == 0) {
        *val = SFLIB_libwork.cond[id];
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(0, 0xFF000113);
        }
        *val = sfd->cond[id];
    }
    return 0;
}

/* Video (5) / audio (6) cannot be enabled on a handle whose video (tr 2) / audio (tr 3) driver is
 * absent. (PS2 0x1B7108) */
static Sint32 sfset_IsCondValid(SFD sfd, Sint32 id, Sint32 val) {
    Sint32 ok;

    if (id == SFD_COND_AUDIO_ON && val == 1 && SFTRN_IsSetup(sfd, SFADXT_TR) == 0) {
        ok = 0;
    } else if (id == SFD_COND_VIDEO_ON && val == 1 && SFTRN_IsSetup(sfd, SFMPV_TR) == 0) {
        ok = 0;
    } else {
        ok = 1;
    }
    return ok;
}

/* Sets a condition of the handle if allowed. */
void SFSET_SetCond(SFD sfd, Sint32 id, Sint32 val) {
    if (sfset_IsCondValid(sfd, id, val)) {
        sfd->cond[id] = val;
    }
}

/* Sets the handle's default value of a condition (restored by a reset). (PS2 0x1B70B8) */
static void sfset_SetUsrCond(SFD sfd, Sint32 id, Sint32 val) {
    if (sfset_IsCondValid(sfd, id, val)) {
        sfd->cond_def[id] = val;
    }
}

/* Apply the condition to each live player that accepts it, then always set the
 * library default. Each player's reset defaults stay unchanged. The PlayStation 2
 * release sets the library default in SFD_SetCond, after the call. (PS2 0x1B6FE0) */
static void sfset_SetCondAll(Sint32 id, Sint32 val) {
    SFD *p;
    Sint32 i;
    SFD hn;

    p = SFLIB_libwork.hn;
    for (i = 0; i < SFD_HN_MAX; i++, p++) {
        hn = *p;
        if (SFLIB_CheckHn(hn) == 0) {
            SFSET_SetCond(hn, id, val);
        }
    }
    SFLIB_libwork.cond[id] = val;
}

/* A null handle selects the library-wide operation. For a single player, check
 * whether the condition is allowed before each write to the current and reset
 * tables. The caller must supply 0 <= id < SFD_COND_NUM. */
Sint32 SFD_SetCond(SFD sfd, Sint32 id, Sint32 val) {
    if (sfd == 0) {
        sfset_SetCondAll(id, val);
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(0, 0xFF000112);
        }
        SFSET_SetCond(sfd, id, val);
        sfset_SetUsrCond(sfd, id, val);
    }
    return 0;
}

/* Handle state: 1 stop, 2 prep, 3 standby, 4 playing, 6 playend, negative after an error. */
Sint32 SFD_GetHnStat(SFD sfd) {
    /* original: the state is read from sfd even after the handle check failed */
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(0, 0xFF000111);
    }
    return sfd->stat;
}
