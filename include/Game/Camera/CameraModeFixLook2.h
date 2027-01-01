#ifndef GAME_CAMERA_CAMERAMODEFIXLOOK2_H
#define GAME_CAMERA_CAMERAMODEFIXLOOK2_H

#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* What CameraModeFixLook2 keeps besides its parameters (name inferred). The rate says where the
 * target is along the line from the eye of the parameters to m_eye2, from 0 to 1. The offsets and
 * the look point change with it from their first value to their second.
 *
 * The E3 2005 prototype (G9SJ8P) displays the offsets as "Boffset1", "Hoffset1", "Boffset2" and
 * "Hoffset2" and the rate as "CurrentRate" (0x8021961C). The names are inferred from these labels
 * and from "BehindOfst" and "HeadOfst" of CameraModeFixLook, which has the same two offsets. */
struct FixLook2Impl {
    /* 0x801C1804: 60 behind the target and 10 above it, m_eye2 and m_look2 at g_defaultEye and
     * g_defaultLook, and the rate 0. */
    FixLook2Impl();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C16C0, called at 0x801C1694 in the scoped pointer's destructor). This compiler
     * keeps checked_delete out of line when its delete calls an inline destructor; without a
     * declared destructor it is expanded into the scoped pointer's destructor (measured). */
    ~FixLook2Impl() {}

    /* 0x00 */ float m_behindOffset1;
    /* 0x04 */ float m_headOffset1;
    /* 0x08 */ float m_behindOffset2;
    /* 0x0C */ float m_headOffset2;
    /* The end of the line, and the second look point. The first ones are in the parameters. */
    /* 0x10 */ Vector3 m_eye2;
    /* 0x1C */ Vector3 m_look2;
    /* The rate of the last update. No function reads it. */
    /* 0x28 */ float m_currentRate;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    FixLook2Impl(const FixLook2Impl &);
    FixLook2Impl &operator=(const FixLook2Impl &);
};
CHECK_OFFSETOF(FixLook2Impl, m_eye2, 0x10);
CHECK_OFFSETOF_GC(FixLook2Impl, m_look2, 0x1C);
CHECK_OFFSETOF_GC(FixLook2Impl, m_currentRate, 0x28);
CHECK_SIZEOF_GC(FixLook2Impl, 0x2C);
CHECK_SIZEOF_PS2(FixLook2Impl, 0x40);

/* PJSCamera::CameraModeFixLook2 (class name from RTTI): a camera that stands behind the target of
 * its camera unit, as CameraModeFixLook does, but blends the look point and both offsets while the
 * target moves along a line. Create allocates 0xB8 bytes. The virtual functions are declared in the
 * order of its vtable (0x8053C038). */
class CameraModeFixLook2 : public PJSCameraMode {
  public:
    /* 0x801C16E8: takes the view from the mode's copy of the parameters, the four offsets from the
     * first four of its m_float, and m_eye2 and m_look2 from its second points (GetExtraEye and
     * GetExtraLook). */
    CameraModeFixLook2(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::FixLook2 (0x801C1328). */
    virtual int GetId();
    /* 0x801C1410. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1384. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C1380). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1600. */
    virtual ~CameraModeFixLook2();

    /* The collision process that OnSwitchOn chose. Null when the request wants none or its
     * allocation failed. */
    /* 0xAC */ boost::shared_ptr<Collision::ProcessBase> m_process;
    /* 0xB4 */ boost::scoped_ptr<FixLook2Impl> m_impl;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLook2(const CameraModeFixLook2 &);
    CameraModeFixLook2 &operator=(const CameraModeFixLook2 &);
};
CHECK_OFFSETOF_GC(CameraModeFixLook2, m_process, 0xAC);
CHECK_OFFSETOF_GC(CameraModeFixLook2, m_impl, 0xB4);
CHECK_SIZEOF_GC(CameraModeFixLook2, 0xB8);
CHECK_SIZEOF_PS2(CameraModeFixLook2, 0xE0);

} // namespace PJSCamera

#endif
