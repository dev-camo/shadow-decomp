/* CRI Sofdec MW player (mwsfdsl.c): the flow limit and the errors of a player's load scheduler, and
 * streams that are played as one movie. */
#include <stddef.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"

/* Whether the load scheduler is in its error state. */
Bool MWSFLSC_IsFsStatErr(LSC lsc) {
    return LSC_GetStat(lsc) == LSC_STAT_ERR;
}

/* In bytes, see LSC_SetFlowLimit. */
void MWSFLSC_SetFlowLimit(MWPLY_OBJ *mwply, Sint32 min) {
    if (mwply->lsc != NULL) {
        LSC_SetFlowLimit(mwply->lsc, min);
    }
}

/* Switches on (sw 1) or off the play of several streams as one movie. Nothing in this game calls
 * this function except mwSfdStop, which the linker dropped as well. (PS2 0x1A2658) */
void mwPlyLinkStm(MWPLY mwply, Sint32 sw) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122642: mwPlyLinkStm: handle is invalid.");
        return;
    }
    if (obj->linkstm == 1 && sw == 0) {
        obj->linkstm_req = 1;
    }
    if (obj->linkstm == 0 && sw == 1) {
        if (SFD_SetConcatPlay(obj->sfd) != 0) {
            MWSFSVM_Error("E99072101 mwPlyLinkStm: can't link stream");
        }
    }
    obj->linkstm = sw;
}
