/* The view window for two view angles: the tangents of half of each. USA (GUPE8P), Japan (GUPJ8P)
 * and PAL (GUPP8P) 0x8000F860-0x8000F8B4: the function has its own 0.5f in .sdata2, so it is a file
 * of its own. The file name is inferred; in the North American Xbox release the function (0x2D710)
 * follows those of CameraUtility.cpp. */
#include "Game/Camera/CameraUtility.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {
namespace Camera {

void GetViewWindow(Vector2 *window, const ViewAngles &angles) {
    window->x = std::tan(0.5f * angles.x);
    window->y = std::tan(0.5f * angles.y);
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
