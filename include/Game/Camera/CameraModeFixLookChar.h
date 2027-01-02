#ifndef GAME_CAMERA_CAMERAMODEFIXLOOKCHAR_H
#define GAME_CAMERA_CAMERAMODEFIXLOOKCHAR_H

#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace PJSCamera {

/* PJSCamera::CameraModeFixLookChar (class name from RTTI): a camera that stands behind the player
 * of its camera unit and looks past the player at a character. Create allocates 0xD0 bytes. The
 * virtual functions are declared in the order of its vtable (0x80542670). */
class CameraModeFixLookChar : public PJSCameraMode {
  public:
    /* 0x801FAA04: takes the view from the mode's copy of the parameters, and the two offsets from
     * the first two of its m_float. */
    CameraModeFixLookChar(const SonicteamUSA::System::Camera::CameraModeParam *params,
                          int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::FixLookChar (0x801FA710). */
    virtual int GetId();
    /* 0x801FA7F8: does nothing without m_target. Without the player it only moves the look
     * point. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801FA76C. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801FA768). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801FA990. */
    virtual ~CameraModeFixLookChar();

    /* How far the eye is behind a point above the player, and how far this point is above the
     * player. The E3 2005 prototype (G9SJ8P) displays them as "BehindOfst" and "HeadOfst"
     * (0x80264B54; names inferred from these labels). */
    /* 0xAC */ float m_behindOffset;
    /* 0xB0 */ float m_headOffset;
    /* The character that the camera looks at. BossCtrlUnit_FixLookCharCamera::Update sets it and
     * m_offset after it has made the mode (names inferred). */
    /* 0xB4 */ boost::weak_ptr<CharInfo> m_target;
    /* The look point as seen from m_target. It turns with the character. */
    /* 0xBC */ Vector3 m_offset;
    /* The collision process that OnSwitchOn chose. Null when the request wants none or its
     * allocation failed. */
    /* 0xC8 */ boost::shared_ptr<Collision::ProcessBase> m_process;

    /* Set m_target and m_offset (names inferred). BossCtrlUnit_FixLookCharCamera::Update calls
     * their out-of-line copies (USA (GUPE8P) 0x802914B0 and 0x8029148C). The PS2 release calls only
     * SetTarget (0x56CD60), which its compiler does because the pointer is taken by value. */
    void SetTarget(boost::weak_ptr<CharInfo> target) {
        m_target = target;
    }
    void SetOffset(const Vector3 &offset) {
        m_offset = offset;
    }

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLookChar(const CameraModeFixLookChar &);
    CameraModeFixLookChar &operator=(const CameraModeFixLookChar &);
};
CHECK_OFFSETOF_GC(CameraModeFixLookChar, m_behindOffset, 0xAC);
CHECK_OFFSETOF_GC(CameraModeFixLookChar, m_target, 0xB4);
CHECK_OFFSETOF_GC(CameraModeFixLookChar, m_offset, 0xBC);
CHECK_OFFSETOF_GC(CameraModeFixLookChar, m_process, 0xC8);
CHECK_SIZEOF_GC(CameraModeFixLookChar, 0xD0);
CHECK_SIZEOF_PS2(CameraModeFixLookChar, 0x100);

} // namespace PJSCamera

#endif
