#ifndef GAME_CAMERAMODEFIXLOOKCHAR_H
#define GAME_CAMERAMODEFIXLOOKCHAR_H

#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace PJSCamera {

/* PJSCamera::CameraModeFixLookChar (class name from RTTI): a camera mode that sets its look point
 * to a point fixed relative to one character info (m_target) and its eye on the line from that look
 * point through a point above a second character info, the one that PlayerManager::GetPlayerByUser
 * returns for the mode's m_unitIndex; then it runs its collision process when it has one. Create
 * allocates 0xD0 bytes. The virtual functions are declared in the order of its vtable
 * (0x80542670). */
class CameraModeFixLookChar : public PJSCameraMode {
  public:
    /* 0x801FAA04. */
    CameraModeFixLookChar(const SonicteamUSA::System::Camera::CameraModeParam *params,
                          int unitIndex);
    /* Creates a mode with new (0x801FA718; name inferred). PJSCameraFactory's constructor
     * registers it with the id 0xE and the name "FixLookChar" (0x801D0634). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 0xE, the id of this mode in PJSCameraFactory (0x801FA710). */
    virtual int GetId();
    /* 0x801FA7F8. Once the owner's character info locks, it passes the player manager
     * (PlayerManager) to PlayerManager::GetPlayerByUser, which reads the manager's player list at
     * once, so a live player manager is required. When the second character info also locks, it
     * divides by the length from the computed look point to the height-adjusted target, so the two
     * points must be distinct with a finite, nonzero separation (the original does not check
     * either). */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* 0x801FA76C. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801FA768). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801FA990. */
    virtual ~CameraModeFixLookChar();

    /* The distance beyond the target point (see m_headOffset) at which OnUpdate places the eye. The
     * constructor sets it to 60 and then to m_float[0] of the mode's copy of the parameter block.
     * The E3 2005 prototype (G9SJ8P) displays this float as "BehindOfst" and the next one as
     * "HeadOfst" (0x80264B54; names inferred from these labels). */
    /* 0xAC */ float m_behindOffset;
    /* The height that OnUpdate adds to the y of the second character info's position for the target
     * point. The constructor sets it to 0 and then to m_float[1] of the mode's copy of the
     * parameter block. */
    /* 0xB0 */ float m_headOffset;
    /* The character info that the look point follows (name inferred). Empty after construction;
     * this file never assigns it. BossCtrlUnit_FixLookCharCamera::Update assigns it (through
     * 0x802914B0, USA (GUPE8P)) after a dynamic cast of the camera mode that CreateCameraMode
     * returns. While it is empty or expired, OnUpdate does nothing. */
    /* 0xB4 */ boost::weak_ptr<CharInfo> m_target;
    /* The look point's offset from m_target's position before rotation by m_target's rotation (name
     * inferred). Constructed from g_zeroVector; BossCtrlUnit_FixLookCharCamera::Update assigns it
     * (through 0x8029148C). */
    /* 0xBC */ Vector3 m_offset;
    /* The shared pointer to the collision process: OnSwitchOn empties it or assigns it the result
     * of a process factory (null when the factory's allocation failed), and OnUpdate runs the
     * process when it is not null (name inferred, as in CameraModeFixLook2). */
    /* 0xC8 */ boost::shared_ptr<Collision::ProcessBase> m_process;

    /* Set m_target and m_offset (names inferred). BossCtrlUnit_FixLookCharCamera::Update calls
     * their out-of-line copies (USA (GUPE8P) 0x802914B0 and 0x8029148C). */
    void SetTarget(const boost::weak_ptr<CharInfo> &target) {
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
CHECK_OFFSETOF(CameraModeFixLookChar, m_behindOffset, 0xAC);
CHECK_OFFSETOF(CameraModeFixLookChar, m_target, 0xB4);
CHECK_OFFSETOF(CameraModeFixLookChar, m_offset, 0xBC);
CHECK_OFFSETOF(CameraModeFixLookChar, m_process, 0xC8);
CHECK_SIZEOF(CameraModeFixLookChar, 0xD0);

} // namespace PJSCamera

#endif
