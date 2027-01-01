#ifndef GAME_CAMERA_CAMERAMODESETEDITOR_H
#define GAME_CAMERA_CAMERAMODESETEDITOR_H

#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeSetEditor (class name from RTTI): a camera that the first pad moves through
 * the stage. PJSCameraFactory registers the mode, but nothing in the GameCube releases asks for it.
 * Create allocates 0xC0 bytes. The virtual functions are declared in the order of its vtable
 * (0x8053C1A0). */
class CameraModeSetEditor : public PJSCameraMode {
  public:
    /* 0x801C6004. */
    CameraModeSetEditor(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::SetEditor (0x801C5D50). */
    virtual int GetId();
    /* 0x801C5DB0. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* Do nothing (0x801C5DAC, 0x801C5DA8). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C5FAC. */
    virtual ~CameraModeSetEditor();

    /* Where the eye is as seen from the look point: m_distance away on the z axis, turned by x
     * radians about the x axis and then by y about the y axis. z is only cleared. */
    /* 0xAC */ Angle3 m_angles;
    /* How far the first stick moves the look point over the ground in an update (10 after
     * construction). Up and down it always moves by 10. */
    /* 0xB8 */ float m_moveSpeed;
    /* 100 after construction. The pad changes it without a limit (0x801C5EEC-0x801C5EF4), so it can
     * become 0 or negative. */
    /* 0xBC */ float m_distance;
};
CHECK_OFFSETOF_GC(CameraModeSetEditor, m_angles, 0xAC);
CHECK_OFFSETOF_GC(CameraModeSetEditor, m_moveSpeed, 0xB8);
CHECK_OFFSETOF_GC(CameraModeSetEditor, m_distance, 0xBC);
CHECK_SIZEOF_GC(CameraModeSetEditor, 0xC0);
CHECK_SIZEOF_PS2(CameraModeSetEditor, 0xF0);

} // namespace PJSCamera

#endif
