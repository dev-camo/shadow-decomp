#ifndef GAME_SHAREDCONSTANTS_H
#define GAME_SHAREDCONSTANTS_H

#include <dolphin/types.h>

/* Constants defined once and read by game units: mostly floats that static initialisers use
 * to convert angles. The header name and constant names are not original. */

/* pi (3.14159274f), in .sdata2 */
extern const float lbl_805FAD38;

/* 30000.0f, in .sdata2. Its readers convert it to an integer (meaning unknown). */
extern const float lbl_805F4BF0;

/* 7, in .sdata2 after the HeavyDogCtrlUnit literals: the number of launcher entries the
 * RocketLauncher constructor allows (it matches the size of HeavyDogVarParam::field_0x144). The
 * constructor loads it from memory instead of folding it, so its definition is not visible there;
 * the unit that defines it is unknown. */
extern const s32 lbl_805F7558;

#endif
