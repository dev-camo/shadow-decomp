#ifndef GAME_CAMERASCREENMANAGER_H
#define GAME_CAMERASCREENMANAGER_H

#include <dolphin/types.h>
#include "Game/CameraScreen.h"
#include "Game/Singleton.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/ViewAngles.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include "rw/rwcore.h"
#include <vector>

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The manager of the camera screens (name inferred: it owns the CameraScreen objects and the
 * RenderWare camera that they share; the class has no RTTI). Its Instance is at USA (GUPE8P)
 * 0x8000DCC0. */
class CameraScreenManager : public Sonicteam::System::Singleton<CameraScreenManager> {
  public:
    CameraScreenManager();
    ~CameraScreenManager();
    /* Replaces the screens with five new CameraScreen objects, one per screen index (behaviour
     * from its body). */
    void fn_80271DB0();
    /* Releases the RenderWare camera, its frame and the rasters that fn_802717C0 created, if
     * there is a camera (the constructor's failure path and the destructor share this code; an
     * inline function, name inferred). */
    inline void ReleaseCamera();
    /* Creates the RenderWare camera at field_0x0 when there is none: a frame, a camera raster and
     * a Z raster of g_screenSize_805F0160's size (also kept at field_0x10 and field_0xC, the
     * camera raster at field_0x4 and field_0x8), the view window lbl_805F0158 and the near and far
     * planes 1 and 30000. If the frame or a raster is missing it releases what it created and
     * leaves field_0x0 null (behaviour from its body). */
    void fn_802717C0();

    /* Return the current screen's type (lbl_805F0174) and its user ID (lbl_805F0170), the index of
     * the camera unit that Transform3DTo2D projects with.
     *
     * Static (inferred): both ignore the object. For Instance()->fn_800623A0(), where the object
     * expression has a call of its own, the compiler evaluates it and calls the copy (USA (GUPE8P)
     * 0x800623A0 and 0x800623A8). It expands a call through a pointer variable, as in
     * GiHPGaugeEnemyImpl::PlaceScene, and a non-static member everywhere. The PS2 release
     * (SLUS-21261) expands every call. */
    static int fn_800623A0() {
        return lbl_805F0174;
    }
    static int fn_800623A8() {
        return lbl_805F0170;
    }
    /* CameraMatrixChangeFor2D::Update calls fn_80271A68 when m_set2D is set (the task named
     * "CameraMatrix->Set2D") and fn_8027195C otherwise (names not established). fn_80271A68 selects
     * screen 0, saves the camera frame's matrix and view window in field_0x38 and field_0x30 and
     * sets the full-screen view window lbl_805F0158 unless it is already (nearly) set;
     * fn_8027195C restores the saved matrix and, when it differs, the saved view window (behaviour
     * from their bodies). The camera and its frame must exist. */
    void fn_8027195C();
    void fn_80271A68();

    /* Set the distance of the camera's near or far clip plane in world units. Matching workaround:
     * inferred inline functions (names inferred, no copies known). In PjsEventScript::Release the
     * original loads the distance before it calls Instance (USA (GUPE8P) 0x801740C8, 0x801740CC),
     * which this compiler does for the argument of an inline call; with a direct call of
     * RwCameraSetFarClipPlane the load comes after it. The PS2 release (SLUS-21261) calls the copy
     * of Instance (0x308B80) in all seven of these statements, but expands Instance where the same
     * functions read the planes (0x3084C8, 0x380F28). Revisit when a copy of one is found. */
    void SetNearPlane(float distance) {
        RwCameraSetNearClipPlane(field_0x0, distance);
    }
    void SetFarPlane(float distance) {
        RwCameraSetFarClipPlane(field_0x0, distance);
    }

    /* The RenderWare camera, created by fn_802717C0. SetNearPlane and SetFarPlane set its clip
     * planes, and TFogSet sets its fog distance (0x88). */
    /* 0x00 */ RwCamera *field_0x0;
    /* Main/parent frame and Z rasters used by CameraScreen (offsets 0x04..0x0C). */
    /* 0x04 */ RwRaster *field_0x4;
    /* 0x08 */ RwRaster *field_0x8;
    /* 0x0C */ RwRaster *field_0xC;
    /* A raster whose width and height TMovieManager::UploadFrame uses as the screen size of the
     * movie quad (meaning otherwise unknown). */
    /* 0x10 */ RwRaster *field_0x10;
    /* The screens of the split-screen table, by index (fn_80271D28 applies one). */
    /* 0x14 */ std::vector<boost::shared_ptr<CameraScreen> > m_screens;
    /* The split mode (fn_80271D84 stores it, fn_80271D8C maps it to screen indices). */
    /* 0x20 */ s32 field_0x20;
    /* The view angles that fn_80271BA8 last set the camera's view window from. */
    /* 0x24 */ ViewAngles field_0x24;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
    /* The view window saved by fn_80271A68. */
    /* 0x30 */ Vector2 field_0x30;
    /* The camera frame's matrix saved by fn_80271A68. */
    /* 0x38 */ Matrix34 field_0x38;
};
CHECK_OFFSETOF(CameraScreenManager, field_0x10, 0x10);
CHECK_OFFSETOF(CameraScreenManager, m_screens, 0x14);
CHECK_OFFSETOF(CameraScreenManager, field_0x20, 0x20);
CHECK_OFFSETOF(CameraScreenManager, field_0x24, 0x24);
CHECK_OFFSETOF(CameraScreenManager, field_0x30, 0x30);
CHECK_OFFSETOF(CameraScreenManager, field_0x38, 0x38);
/* The size follows from Game/CameraScreen.cpp's .bss, which ends with a copy of the static object:
 * the next file's .bss starts 0x68 bytes after the copy (USA (GUPE8P) 0x80584268). */
CHECK_SIZEOF(CameraScreenManager, 0x68);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Configures the active screen/viewport and camera mode of the manager (behaviour inferred from
 * their bodies and callers in RenderStatic.cpp; fn_80271D84 stores value at offset 0x20 of it). */
void fn_80271BA8(SonicteamUSA::System::Camera::CameraScreenManager *singleton, s32 mode);
void fn_80271D28(SonicteamUSA::System::Camera::CameraScreenManager *singleton, s32 index);
void fn_80271D84(SonicteamUSA::System::Camera::CameraScreenManager *singleton, s32 value);
/* Returns the screen type of user index in the singleton's split mode, the word at 0x20
 * (GetScreenType; behaviour from its body). Requires the mode in 0..2 and index in 0..1: the lookup
 * indexes the table without a check, and mode 3's table entry is null. The result is 0..4, or -1
 * for user 1 in mode 0, which has no second screen. PJSCamera::CameraModeGeneral passes the result
 * to ProjectPosition and fn_80272DB0, which writes (1.0, 1.0) for -1. */
int fn_80271D8C(const SonicteamUSA::System::Camera::CameraScreenManager *singleton, int index);
}

#endif
