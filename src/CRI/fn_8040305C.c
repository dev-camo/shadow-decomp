/* CRI Sofdec MW player: the vertical sync wait the game calls between the resource hooks
 * (mwsfdrsc.c) and the load scheduler accessors (mwsfdsl.c).
 *
 * The function has no counterpart in the RE4 GameCube decompilation. Its name is from an unstripped
 * PS2 binary of Sonic Heroes, where the function stands next to the two resource hooks, too. The
 * original file name is unknown, so the unit keeps a placeholder name.
 */
#include "CRI/adx.h"

/* Waits for the next vertical sync (ADXM_WaitVsync). */
void mwPlySwitchToIdle(void) {
    ADXM_WaitVsync();
}
