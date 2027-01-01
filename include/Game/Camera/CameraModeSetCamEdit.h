#ifndef GAME_CAMERA_CAMERAMODESETCAMEDIT_H
#define GAME_CAMERA_CAMERAMODESETCAMEDIT_H

#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeSetCamEdit (class name from RTTI): the camera of the set camera editor,
 * moved with the first pad. The North American Xbox release still contains the editor (0x166640 to
 * 0x16DB80). In the GameCube releases PJSCameraFactory registers the mode, but nothing asks for it.
 * Create allocates 0xD4 bytes. The virtual functions are declared in the order of its vtable
 * (0x8053C160). */
class CameraModeSetCamEdit : public PJSCameraMode {
  public:
    /* 0x801C5CD4. */
    CameraModeSetCamEdit(const SonicteamUSA::System::Camera::CameraModeParam *params,
                         int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::SetCamEdit (0x801C55D4). */
    virtual int GetId();
    /* 0x801C5C48. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* Do nothing (0x801C5C44, 0x801C5C40). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C5C7C. */
    virtual ~CameraModeSetCamEdit();

    /* The two updates (names inferred). MoveCamera (0x801C593C) moves the eye and the look point
     * together, MoveEyeOrLook (0x801C562C) only one of them at a time. */
    void MoveCamera();
    void MoveEyeOrLook();

    /* Where the eye is as seen from the look point: m_distance away on the z axis, turned by x
     * radians about the x axis and then by y about the y axis. z is only cleared. */
    /* 0xAC */ Angle3 m_angles;
    /* How far a stick moves the look point in an update (2.5 after construction). The distance
     * changes by 0.4 times as much. */
    /* 0xB8 */ float m_moveSpeed;
    /* 100 after construction. The pad changes it without a limit (0x801C5754-0x801C575C and
     * 0x801C5B10-0x801C5B18), so it can become 0 or negative. */
    /* 0xBC */ float m_distance;
    /* What the pad may change, all 1 after construction. MoveCamera reads the first four.
     *
     * The editor of the Xbox release clears some of them for one of its steps and sets them again
     * afterwards: m_moveTogether where the pad places an eye and a look point (CameraEditEye,
     * 0x167110, and CameraEditParam for a mode with a second pair, 0x16A90F), m_canMoveLook and
     * m_canMoveEye where CameraEditParam only edits numbers (0x16A949 and 0x16A94F), and
     * m_canMoveLook in CameraEditRange (0x16BB7B). The names are inferred. */
    /* 0xC0 */ int m_canMoveLook;
    /* While this is 0 the eye stays where it is, and m_canTurn and m_canChangeDistance have no
     * effect. */
    /* 0xC4 */ int m_canMoveEye;
    /* 0xC8 */ int m_canTurn;
    /* 0xCC */ int m_canChangeDistance;
    /* Whether OnUpdate calls MoveCamera, not MoveEyeOrLook. */
    /* 0xD0 */ int m_moveTogether;
};
CHECK_OFFSETOF_GC(CameraModeSetCamEdit, m_angles, 0xAC);
CHECK_OFFSETOF_GC(CameraModeSetCamEdit, m_moveSpeed, 0xB8);
CHECK_OFFSETOF_GC(CameraModeSetCamEdit, m_distance, 0xBC);
CHECK_OFFSETOF_GC(CameraModeSetCamEdit, m_canMoveLook, 0xC0);
CHECK_OFFSETOF_GC(CameraModeSetCamEdit, m_moveTogether, 0xD0);
CHECK_SIZEOF_GC(CameraModeSetCamEdit, 0xD4);
CHECK_SIZEOF_PS2(CameraModeSetCamEdit, 0x100);

} // namespace PJSCamera

#endif
