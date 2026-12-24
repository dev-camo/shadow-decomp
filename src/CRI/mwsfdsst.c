/* CRI Sofdec MW player (mwsfdsst.c, MWSST): a second sound stream, decoded by a library that
 * registers itself (mwsstmng.ifc). No such library is in this game, so none of these functions does
 * anything; every player has an MWSST_OBJ all the same. */
#include <stddef.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/sj.h"

/* element stream ids of the side streams start here */
#define SFSST_STMID_BASE 0xC0

MWSST_MNG mwsstmng = {0};

void MWSST_Finish(void);
void MWSST_DestroyCoreHn(MWSST hn);
MWSST_MNG *MWSST_GetMngPtr(void);
MWSST_IF *MWSST_GetIfTbl(void);
Bool MWSST_IsEnable(MWSST sst);

/* The library is finished with the last side stream. */
void MWSST_Finish(void) {
    MWSST_MNG *mng;
    MWSST_IF *ifc;

    mng = MWSST_GetMngPtr();
    ifc = MWSST_GetIfTbl();
    if (ifc != NULL && mng->cnt != 0) {
        mng->cnt--;
        if (mng->cnt == 0 && ifc->Finish != NULL) {
            ifc->Finish();
        }
    }
}

void MWSST_DestroyCoreHn(MWSST hn) {
    MWSST_IF *ifc;

    ifc = MWSST_GetIfTbl();
    if (hn != NULL && ifc != NULL && ifc->Destroy != NULL) {
        ifc->Destroy(hn);
    }
}

/* Starts the side stream on its ring buffer joint. */
void MWSST_StartSj(MWSST sst) {
    MWSST_IF *ifc;
    MWSST hn;
    SJ sj;

    if (MWSST_IsEnable(sst) == TRUE) {
        ifc = MWSST_GetIfTbl();
        hn = sst->hn;
        sj = sst->sj;
        if (ifc != NULL && ifc->StartSj != NULL) {
            ifc->StartSj(hn, sj);
        }
    }
}

void MWSST_Stop(MWSST sst) {
    MWSST_IF *ifc;
    MWSST hn;

    if (MWSST_IsEnable(sst) == TRUE) {
        ifc = MWSST_GetIfTbl();
        hn = sst->hn;
        if (ifc != NULL && ifc->Stop != NULL) {
            ifc->Stop(hn);
        }
    }
}

/* 0 without a side stream. */
Sint32 MWSST_GetStat(MWSST sst) {
    Sint32 stat = 0;
    MWSST_IF *ifc;
    MWSST hn;

    if (MWSST_IsEnable(sst) != TRUE) {
        return 0;
    }
    ifc = MWSST_GetIfTbl();
    hn = sst->hn;
    if (ifc != NULL && ifc->GetStat != NULL) {
        stat = ifc->GetStat(hn);
    }
    return stat;
}

void MWSST_Pause(MWSST sst, Sint32 sw) {
    MWSST_IF *ifc;
    MWSST hn;

    if (MWSST_IsEnable(sst) == TRUE) {
        ifc = MWSST_GetIfTbl();
        hn = sst->hn;
        if (ifc != NULL && ifc->Pause != NULL) {
            ifc->Pause(hn, sw);
        }
    }
}

void MWSST_SetOutVol(MWSST sst, Sint32 vol) {
    MWSST_IF *ifc;
    MWSST hn;

    if (MWSST_IsEnable(sst) == TRUE) {
        ifc = MWSST_GetIfTbl();
        hn = sst->hn;
        if (ifc != NULL && ifc->SetOutVol != NULL) {
            ifc->SetOutVol(hn, vol);
        }
    }
}

/* 0 without a side stream. */
Sint32 MWSST_GetOutVol(MWSST sst) {
    Sint32 vol = 0;
    MWSST_IF *ifc;
    MWSST hn;

    if (MWSST_IsEnable(sst) != TRUE) {
        return 0;
    }
    ifc = MWSST_GetIfTbl();
    hn = sst->hn;
    if (ifc != NULL && ifc->GetOutVol != NULL) {
        vol = ifc->GetOutVol(hn);
    }
    return vol;
}

/* Empties the ring and sets it again as the decoder's output for the side stream.
 * (sic) MWSST_Stop gets the handle of the library here and in MWSST_Destroy, not sst. */
void MWSST_Reset(MWPLY_OBJ *mwply) {
    SFD sfd;
    MWSST sst;
    MWSST hn;
    SJ sj;
    Sint32 stmno;

    sfd = mwply->sfd;
    sst = &mwply->sst;
    hn = sst->hn;
    sj = sst->sj;
    stmno = sst->stmno;
    if (MWSST_IsEnable(sst) != TRUE) {
        return;
    }
    if (hn != NULL) {
        MWSST_Stop(hn);
    }
    SJ_Reset(sj);
    SFD_SetElementOutSj(sfd, SFSST_STMID_BASE + stmno, sj, NULL, NULL);
}

void MWSST_Destroy(MWSST sst) {
    MWSST hn;
    SJ sj;

    if (MWSST_IsEnable(sst) == TRUE) {
        hn = sst->hn;
        sj = sst->sj;
        if (hn != NULL) {
            MWSFSVM_GotoIdleBorder();
            MWSST_Stop(hn);
            sst->used = 0;
            MWSST_DestroyCoreHn(hn);
            SJ_Destroy(sj);
            sst->hn = NULL;
            MWSST_Finish();
        }
    }
}

MWSST_MNG *MWSST_GetMngPtr(void) {
    return &mwsstmng;
}

MWSST_IF *MWSST_GetIfTbl(void) {
    return mwsstmng.ifc;
}

/* A side stream exists only when a library is registered and the object has a handle of it. */
Bool MWSST_IsEnable(MWSST sst) {
    if (MWSST_GetIfTbl() == NULL) {
        return FALSE;
    }
    if (sst->used != 1) {
        return FALSE;
    }
    if (sst->hn == NULL) {
        return FALSE;
    }
    return TRUE;
}
