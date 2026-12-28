/* The view window for two view angles: the tangents of half of each. USA (GUPE8P), Japan (GUPJ8P)
 * and PAL (GUPP8P) 0x8000F860-0x8000F8B4: the function has its own 0.5f in .sdata2, so it is a file
 * of its own. The file name is inferred; in the North American Xbox release the function (0x2D710)
 * follows those of Game/CameraUtility.cpp. */
#include "Game/CameraUtility.h"
#include "Game/Geometry.h"
#include <cmath>

using SonicteamUSA::System::Camera::ViewAngles;

extern "C" {

void fn_8000F860(Vector2 *tangents, const ViewAngles *angles) {
    tangents->x = std::tan(0.5f * angles->x);
    tangents->y = std::tan(0.5f * angles->y);
}
}
