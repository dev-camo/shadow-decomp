#ifndef GAME_FN_80015D68_H
#define GAME_FN_80015D68_H

#include "Game/SharedConstants.h"
#include <cmath>

/* Header inline clamped arccosine (placeholder name; original name and owning header are unknown).
 * Returns 0.0f for value > 1.0f, half of lbl_805FAD38 (pi) for value < -1.0f, and acosf(value) for
 * value in [-1.0f, 1.0f] (including -1.0f and 1.0f; behaviour from its body).
 *
 * Because its body calls MSL's inline acosf, under -inline noauto,level=1 callers branch to the
 * kept weak copy in Game/fn_80015B60.cpp (USA (GUPE8P) 0x80015D68) while emitting a discarded weak
 * copy whose -1.0f literal places .sdata2 literals in the original order in Game/fn_800930AC.cpp.
 */
extern "C" inline float fn_80015D68(float value) {
    if (value > 1.0f) {
        return 0.0f;
    }
    if (value < -1.0f) {
        return 0.5f * lbl_805FAD38;
    }
    return acosf(value);
}

#endif
