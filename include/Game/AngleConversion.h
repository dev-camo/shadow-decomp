#ifndef GAME_ANGLECONVERSION_H
#define GAME_ANGLECONVERSION_H

#include "Game/SharedConstants.h"

/* Angle helpers shared by game units. The header name is not original. */

/* Converts degrees to radians (name inferred). */
inline float DegreesToRadians(float degrees) {
    return degrees * (lbl_805FAD38 / 180.0f);
}

/* Converts radians to degrees (name inferred, the counterpart of DegreesToRadians).
 * Matching workaround: the helper is inferred. In DevilDoomCtrlUnit_WingControl's command
 * handler the original multiplies the argument by the quotient (fmuls with the argument first),
 * and BkLarva's model placement (0x8018B12C, USA (GUPE8P)) computes 180 / pi before loading each
 * angle; this call gives both orders and the expression written out in place does not. Revisit if
 * the original angle helpers are found. */
inline float RadiansToDegrees(float radians) {
    return radians * (180.0f / lbl_805FAD38);
}

/* Matching workaround: the call to DegreesToRadians is inferred. The first two calls to
 * fn_8000AB90 (0x8000AB40 and 0x8000AB4C) precede its only linked copy. TargetSwitch needs
 * its own discarded copy after UpdatePosition to put 180.0f before 360.0f in .sdata2.
 * Writing the conversion directly here inlines it into UpdatePosition, growing that function
 * from 240 to 248 bytes. It also expands calls in other files. Revisit if the original angle
 * helpers are found. */
extern "C" inline float fn_8000AB90(float degrees) {
    return DegreesToRadians(degrees);
}

#endif
