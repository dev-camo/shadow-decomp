#ifndef GAME_CAMERA_CAMERASCREEN_H
#define GAME_CAMERA_CAMERASCREEN_H

#include "Game/Math/Rect.h"
#include "Game/GameState/ScreenMode.h"
#include "rw/rwcore.h"
#include "layout_check.h"

struct Vector2;

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* A part of the picture with rasters of its own (class name from RTTI: CameraScreenManager holds
 * its screens in shared pointers whose counter is sp_counted_base_impl<CameraScreen *,
 * checked_deleter<CameraScreen>>). There is one for each ScreenType from Full to Lower. */
class CameraScreen {
  public:
    /* ScreenType::Full borrows the manager's frame buffer and Z buffer. The other types get two new
     * rasters, which cover the screen's rectangle (GetScreenRectangle) in the manager's parent
     * frame buffer and in its Z buffer. The manager's rasters have to exist and to outlive the
     * screen, and nothing checks whether the new ones can be created. */
    CameraScreen(int screenType);
    /* Destroys the two rasters unless they are the manager's. The camera must not use them any
     * more. */
    ~CameraScreen();
    /* Gives the manager's camera this screen's frame buffer and Z buffer. */
    void Apply();

    /* 0x0 */ int m_screenType;
    /* 0x4 */ RwRaster *m_frameBuffer;
    /* 0x8 */ RwRaster *m_zBuffer;
};
CHECK_SIZEOF(CameraScreen, 0xC);

/* The names of the next four functions are original: the North American Xbox release gives them in
 * full in the messages of their checks (0x2CC20, 0x2CC50, 0x2CC80 and 0x2CCB0), where the
 * parameters are called UserID and ScreenType. The GameCube releases check nothing, so the mode has
 * to be one of ScreenMode, the user 0 or 1, and the type one from Full to Lower. */

/* Returns the screen type of a user in a screen mode. */
int GetScreenType(int screenMode, int userId);
/* Returns the user that a screen belongs to. */
int GetScreenUserID(int screenType);
/* Return the part of the picture that a screen covers and the part that its 2D elements are placed
 * in, both in pixels. The two are the same in the GameCube releases. The North American Xbox
 * release draws the picture with 512 by 384 pixels into a texture (0x4E5D64), but the 2D elements
 * with the display's 640 by 480 (0x541A5C). */
Rect<int> *GetScreenRectangle(int screenType);
Rect<int> *Get2DDrawRectangle(int screenType);
/* Stores the factors by which the view angles of a camera change when it draws a screen (name
 * inferred). The vertical angle grows by 480/448. The left and the right half take half of the
 * horizontal angle, the upper and the lower half take half of the vertical one, and in these four
 * both angles grow by another quarter. For ScreenType::None both factors are 1. */
void GetViewAngleScale(Vector2 *scale, int screenType);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
