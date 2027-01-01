#ifndef GAME_CAMERA_CAMERASCREENMANAGER_H
#define GAME_CAMERA_CAMERASCREENMANAGER_H

#include <dolphin/types.h>
#include "Game/Camera/CameraScreen.h"
#include "Game/System/Singleton.h"
#include "Game/Math/Rect.h"
#include "Game/Math/ViewAngles.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include "rw/rwcore.h"
#include <vector>

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The aspect ratio of the view angles, about 640/485. Nothing changes it, but it is not const: the
 * compiler would put a const float into .sdata2. The names of these four variables are inferred. */
extern float g_aspectRatio;
/* The size of the picture in pixels, 640 by 480. */
extern Size<int> g_screenSize;
/* The screen that is being drawn, one of ScreenType, and the user it belongs to. */
extern int g_currentScreenType;
extern int g_currentUserID;

/* Owns the RenderWare camera that draws the game, its rasters and the screens into which the
 * picture can be divided (name inferred from CameraScreen; the class has no RTTI). Its Instance is
 * at USA (GUPE8P) 0x8000DCC0. The names of the members are inferred. */
class CameraScreenManager : public Sonicteam::System::Singleton<CameraScreenManager> {
  public:
    CameraScreenManager();
    ~CameraScreenManager();
    /* Creates the screens anew, one for each ScreenType from Full to Lower. */
    void CreateScreens();
    /* Returns the screen type of a user, 0 or 1, in the present screen mode (GetScreenType). */
    int GetUserScreenType(int userId) const;
    void SetScreenMode(int screenMode);
    /* Lets the camera draw a screen, unless it is the current one or the type is
     * ScreenType::None. */
    void SetCurrentScreen(int screenType);
    /* Gives the camera the position, direction and view angles of a camera unit, adjusted to the
     * screen of the user with the same number. */
    void SetView(int unitIndex);
    /* Set2D selects the whole picture and gives the camera an identity matrix and the default view
     * window, for drawing 2D elements. Reset2D restores the matrix and the view window that the
     * camera had before, but not the screen. The words are those of the tasks that call them,
     * "CameraMatrix->Set2D" and "CameraMatrix->Reset2D" (CameraMatrixChangeFor2D). */
    void Set2D();
    void Reset2D();
    /* Creates the camera with its frame, its frame buffer and its Z buffer when there is none. If
     * the frame or a raster is missing, it releases the rest and leaves m_camera null. */
    void CreateCamera();
    /* Destroys the camera with its frame and its rasters. The destructor and CreateCamera, which
     * expand it here, call it in the PS2 release (SLUS-21261, 0x5490A0) and in the North American
     * Xbox release (0x2BE80). The linker dropped the copy of the GameCube releases. */
    void ReleaseCamera();

    /* Static (inferred): both ignore the object. For Instance()->GetCurrentUserID(), where the
     * object expression has a call of its own, the compiler evaluates it and calls the copy (USA
     * (GUPE8P) 0x800623A0 and 0x800623A8). It expands a call through a pointer variable, as in
     * GiHPGaugeEnemyImpl::PlaceScene, and a non-static member everywhere. The PS2 release
     * (SLUS-21261) expands every call. */
    static int GetCurrentScreenType() {
        return g_currentScreenType;
    }
    static int GetCurrentUserID() {
        return g_currentUserID;
    }

    /* Set the distance of the camera's near or far clip plane in world units. Matching workaround:
     * inferred inline functions (names inferred, no copies known). In PjsEventScript::Release the
     * original loads the distance before it calls Instance (USA (GUPE8P) 0x801740C8, 0x801740CC),
     * which this compiler does for the argument of an inline call; with a direct call of
     * RwCameraSetFarClipPlane the load comes after it. The PS2 release (SLUS-21261) calls the copy
     * of Instance (0x308B80) in all seven of these statements, but expands Instance where the same
     * functions read the planes (0x3084C8, 0x380F28). Revisit when a copy of one is found. */
    void SetNearPlane(float distance) {
        RwCameraSetNearClipPlane(m_camera, distance);
    }
    void SetFarPlane(float distance) {
        RwCameraSetFarClipPlane(m_camera, distance);
    }

    /* 0x00 */ RwCamera *m_camera;
    /* The frame buffer of the whole picture, the raster of which the frame buffers of the other
     * screens are parts, and the Z buffer of the whole picture. In the GameCube releases the first
     * two and m_displayFrameBuffer are the same raster. The North American Xbox release (0x2BFC0)
     * draws the picture into a texture, m_parentFrameBuffer, of which m_frameBuffer is a part. */
    /* 0x04 */ RwRaster *m_frameBuffer;
    /* 0x08 */ RwRaster *m_parentFrameBuffer;
    /* 0x0C */ RwRaster *m_zBuffer;
    /* The frame buffer of the display. The loading screen draws into it, and a movie is stretched
     * to its size (TMovieManager::UploadFrame). */
    /* 0x10 */ RwRaster *m_displayFrameBuffer;
    /* By ScreenType. */
    /* 0x14 */ std::vector<boost::shared_ptr<CameraScreen> > m_screens;
    /* One of ScreenMode. */
    /* 0x20 */ int m_screenMode;
    /* The view angles that the camera's view window was last set to by SetView. */
    /* 0x24 */ ViewAngles m_viewAngles;
    /* Nothing uses these four bytes. */
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
    /* What Set2D saves for Reset2D. */
    /* 0x30 */ Vector2 m_savedViewWindow;
    /* 0x38 */ Matrix34 m_savedMatrix;
};
CHECK_OFFSETOF(CameraScreenManager, m_displayFrameBuffer, 0x10);
CHECK_OFFSETOF(CameraScreenManager, m_screens, 0x14);
CHECK_OFFSETOF(CameraScreenManager, m_screenMode, 0x20);
CHECK_OFFSETOF(CameraScreenManager, m_viewAngles, 0x24);
CHECK_OFFSETOF(CameraScreenManager, m_savedViewWindow, 0x30);
CHECK_OFFSETOF_GC(CameraScreenManager, m_savedMatrix, 0x38);
/* The size follows from CameraScreen.cpp's .bss, which ends with a copy of the static object:
 * the next file's .bss starts 0x68 bytes after the copy (USA (GUPE8P) 0x80584268). */
CHECK_SIZEOF_GC(CameraScreenManager, 0x68);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
