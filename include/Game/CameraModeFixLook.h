#ifndef GAME_CAMERAMODEFIXLOOK_H
#define GAME_CAMERAMODEFIXLOOK_H

#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFixLook (class name from RTTI): a camera mode that takes its look point from
 * its copy of the parameter block and puts its eye on the line from the look point through a point
 * offset from the target of its camera unit, at a signed distance from that point, then runs its
 * collision process when it has one. Create allocates 0xBC bytes. The virtual functions are
 * declared in the order of its vtable (0x8053BFF8). */
class CameraModeFixLook : public PJSCameraMode {
  public:
    /* 0x801C12A0: sets m_behindOffset and m_headOffset to 60 and 0, replaces the record at 0x0 with
     * one built from the mode's copy of the parameter block and then takes m_behindOffset and
     * m_headOffset from the first two of that copy's m_float. */
    CameraModeFixLook(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* Creates a mode with new (0x801C0FE8; name inferred). PJSCameraFactory's constructor
     * registers it with the id 8 and the name "FixLook" (0x801D05A8). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 8, the id of this mode in PJSCameraFactory (0x801C0FE0). */
    virtual int GetId();
    /* 0x801C1134. */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* 0x801C103C. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C1038). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1238. */
    virtual ~CameraModeFixLook();

    /* OnUpdate sets the eye to its target point plus this times the unit direction from the look
     * point to the target point (see OnUpdate for the zero-vector case). The constructor copies it
     * from the parameter block without a sign check. The E3 2005 prototype (G9SJ8P) displays this
     * float as "BehindOfst" and the next one as "HeadOfst" (0x802192A4; names inferred from these
     * labels). */
    /* 0xAC */ float m_behindOffset;
    /* OnUpdate adds the target's vector at 0x30 times this to the target's vector at 0x0. */
    /* 0xB0 */ float m_headOffset;
    /* The shared pointer to the collision process: OnSwitchOn empties it or assigns it the result
     * of a process factory (null when the factory's allocation failed), and OnUpdate runs the
     * process when it is not null (name inferred). */
    /* 0xB4 */ boost::shared_ptr<Collision::ProcessBase> m_process;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLook(const CameraModeFixLook &);
    CameraModeFixLook &operator=(const CameraModeFixLook &);
};
CHECK_OFFSETOF(CameraModeFixLook, m_behindOffset, 0xAC);
CHECK_OFFSETOF(CameraModeFixLook, m_headOffset, 0xB0);
CHECK_OFFSETOF(CameraModeFixLook, m_process, 0xB4);
CHECK_SIZEOF(CameraModeFixLook, 0xBC);

} // namespace PJSCamera

#endif
