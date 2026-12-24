/* CRI Sofdec MW player (mwsfdrsc.c): what a console has to do when the player waits. */
#include "CRI/adx.h"
#include "CRI/mwsfd.h"
#include "CRI/mwsfdrsc.h"

/* Lets the threads for the idle time work until the next vertical sync. */
void mwPlySwitchToIdle(void) {
    ADXM_WaitVsync();
}

/* The player calls these two before and after it waits for the end of the idle server. The GameCube
 * has nothing to save. */
void mwPlySaveRsc(void) {}

void mwPlyRestoreRsc(void) {}
