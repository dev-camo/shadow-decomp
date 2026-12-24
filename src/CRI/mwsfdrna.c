/* CRI Sofdec MW player (mwsfdrna.c): the volume of the sound. */
#include "CRI/mwsfd.h"

/* Sets the volume of the movie audio (1/10 dB, <= 0). */
void MWSFRNA_SetOutVol(MWPLY_OBJ *mwply, Sint32 vol) {
    SFD_SetOutVol(mwply->sfd, vol);
}

/* Volume of the movie audio (1/10 dB, <= 0). */
Sint32 MWSFRNA_GetOutVol(MWPLY_OBJ *mwply) {
    return SFD_GetOutVol(mwply->sfd);
}
