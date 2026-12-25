#ifndef GAME_SAFEACOS_H
#define GAME_SAFEACOS_H

#include "Game/SharedConstants.h"
#include <cmath>

/* Returns the arc cosine of value, also when it is a little outside [-1, 1] (inline function; the
 * name and the name of this header are inferred). It contains a call of the library's inline acosf,
 * so its callers do not expand it; its copy is at USA (GUPE8P) 0x80015D68, in MotionUtility.cpp.
 * The copy that fn_800930AC.cpp compiles, which the linker drops, puts that file's constants into
 * the original order. */
inline float SafeAcos(float value) {
    if (value > 1.0f) {
        return 0.0f;
    }
    if (value < -1.0f) {
        //! @bug The arc cosine of -1 is pi (lbl_805FAD38), not half of it.
        return 0.5f * lbl_805FAD38;
    }
    return acosf(value);
}

#endif
