#ifndef GAME_WRAPANGLE_H
#define GAME_WRAPANGLE_H

#include "Game/SharedConstants.h"

/* Brings an angle that is at most one turn outside the range -pi to pi back into it, by adding
 * or subtracting 2 pi once (name inferred). UpDownReel and Vehicle::TVehicleCarMove expand it.
 * The header name is not original; it is kept apart from Game/AngleConversion.h so that the
 * other units including that header keep their compiler-numbered names. */
static inline float WrapAngle(float angle) {
    if (angle < -lbl_805FAD38) {
        angle += 2.0f * lbl_805FAD38;
    } else if (angle > lbl_805FAD38) {
        angle -= 2.0f * lbl_805FAD38;
    }
    return angle;
}

#endif
