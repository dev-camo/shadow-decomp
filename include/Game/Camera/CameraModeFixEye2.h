#ifndef GAME_CAMERA_CAMERAMODEFIXEYE2_H
#define GAME_CAMERA_CAMERAMODEFIXEYE2_H

#include "Game/Camera/PJSCameraMode.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* What CameraModeFixEye2 keeps besides its parameters (name inferred). The E3 2005 prototype
 * (G9SJ8P) displays the three members as "Eye1", "Eye2" and "CurrentRate" (0x80218C60). */
struct FixEye2Impl {
    /* 0x801C0F90: both eyes at g_defaultEye, and the rate 0. */
    FixEye2Impl();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C0E68, called at 0x801C0E3C in the scoped pointer's destructor). This compiler
     * keeps checked_delete out of line when its delete expression expands a declared inline
     * destructor; without a declared destructor, checked_delete is expanded into the scoped
     * pointer's destructor (measured). */
    ~FixEye2Impl() {}

    /* The two ends of the line on which the camera moves. */
    /* 0x00 */ Vector3 m_eye1;
    /* 0x0C */ Vector3 m_eye2;
    /* Where on this line the camera is: 0 at m_eye1, 1 at m_eye2. No function reads it. */
    /* 0x18 */ float m_currentRate;
};
CHECK_SIZEOF_GC(FixEye2Impl, 0x1C);
CHECK_SIZEOF_PS2(FixEye2Impl, 0x30);

/* PJSCamera::CameraModeFixEye2 (class name from RTTI): a camera that looks at the target of its
 * camera unit from the nearest point of the line between two eyes. Create allocates 0xB0 bytes. The
 * virtual functions are declared in the order of its vtable (0x8053BFB8). */
class CameraModeFixEye2 : public PJSCameraMode {
  public:
    /* 0x801C0E90: takes the view, whose eye is the first one, and the second eye (GetExtraEye) from
     * the mode's copy of the parameters. */
    CameraModeFixEye2(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::FixEye2 (0x801C0C9C). */
    virtual int GetId();
    /* 0x801C0CFC. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* Do nothing (0x801C0CF8, 0x801C0CF4). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C0DB4. */
    virtual ~CameraModeFixEye2();

    /* 0xAC */ boost::scoped_ptr<FixEye2Impl> m_impl;
};
CHECK_OFFSETOF_GC(CameraModeFixEye2, m_impl, 0xAC);
CHECK_SIZEOF_GC(CameraModeFixEye2, 0xB0);
CHECK_SIZEOF_PS2(CameraModeFixEye2, 0xE0);

} // namespace PJSCamera

#endif
