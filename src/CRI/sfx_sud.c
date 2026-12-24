/* CRI SFX (sfx_sud.c): starts and ends the library for the user data of the pictures (sud_lib.c).
 */
#include "CRI/sfx.h"
#include "CRI/sud.h"

void SFXSUD_Init(void) {
    SUD_Init();
}

void SFXSUD_Finish(void) {
    SUD_Finish();
}
