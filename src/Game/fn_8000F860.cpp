/* The tangents of half of two view angles. USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P)
 * 0x8000F860-0x8000F8B4: the function has its own 0.5f in .sdata2, so it is a file of its own.
 * The file name is a placeholder after the function. */
#include "Game/CameraModeUser.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

extern "C" {

void fn_8000F860(Vector2 *tangents, const UnkViewAngles_80171D6C *angles) {
    tangents->x = std::tan(0.5f * angles->x);
    tangents->y = std::tan(0.5f * angles->y);
}
}
