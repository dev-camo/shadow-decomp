#ifndef GAME_GADGET_GADGETDEBUG_H
#define GAME_GADGET_GADGETDEBUG_H

#include "Game/Math/Vector3.h"

/* Three thin lines in the default colour that cross in center, one along each axis, each from
 * halfLength before it to halfLength behind it. */
void DrawDebugCross(const Vector3 &center, float halfLength);

#endif
