#ifndef GAME_CAMERA_PJSCAMERACOLLISION_H
#define GAME_CAMERA_PJSCAMERACOLLISION_H

#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace PJSCamera {
namespace Collision {

/* The collision processes (class names from RTTI) correct the eye of a camera mode when an obstacle
 * is in the way. The modes FixLook, FixLook2 and FixLookChar create one for a request without
 * CameraRequest::FLAG_NO_COLLI, and Vehicle::TVehicleCamera has a ProcessRay2Eye. They run it after
 * they have placed the eye. The names of the functions are inferred. Addresses in this header are
 * USA (GUPE8P) ones. */
class ProcessBase {
  public:
    virtual ~ProcessBase() {}
    /* Forgets the last update. Only the constructor of ProcessDeltaMoveNoLook calls it. */
    virtual void Reset() = 0;
    /* Lets PullEyeBeforeObstacle correct the eye; ProcessDeltaMoveNoLook does so only under the
     * conditions named there. Returns the result of that function, or false without the call. The
     * result says whether the first test found an obstacle, not whether the eye has moved. No
     * caller uses it. */
    virtual bool Update(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 &headPoint,
                        const Vector3 &targetPosition) = 0;
};
CHECK_SIZEOF(ProcessBase, 0x4);

/* Calls PullEyeBeforeObstacle on the first update after Reset. Later it does so only when the eye
 * is not where the last update left it, and there is an obstacle on the way from there to the eye
 * or up to 0.2 metres beyond the eye. What only stands between the target and the eye has no effect
 * then. */
class ProcessDeltaMoveNoLook : public ProcessBase {
  public:
    enum Flag {
        /* There has been no update since Reset, so there is no earlier eye to start from. */
        FLAG_RESET = 0
    };

    /* 0x801C6E08. */
    ProcessDeltaMoveNoLook();
    /* 0x801C6DAC. */
    virtual ~ProcessDeltaMoveNoLook();
    /* 0x801C6D60. */
    virtual void Reset();
    /* 0x801C6D1C. */
    virtual bool Update(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 &headPoint,
                        const Vector3 &targetPosition);
    /* 0x801C6A98: decides about the call and makes it. Update then keeps the eye for the next
     * time. */
    bool PullEyeIfMoveBlocked(SonicteamUSA::System::Camera::CameraMode *mode,
                              const Vector3 &headPoint, const Vector3 &targetPosition);

    /* 0x4 */ BitSet32 m_flags;
    /* The eye after the last update. */
    /* 0x8 */ Vector3 m_lastEye;
};
CHECK_OFFSETOF(ProcessDeltaMoveNoLook, m_flags, 0x4);
CHECK_OFFSETOF_GC(ProcessDeltaMoveNoLook, m_lastEye, 0x8);
CHECK_SIZEOF_GC(ProcessDeltaMoveNoLook, 0x14);
CHECK_SIZEOF_PS2(ProcessDeltaMoveNoLook, 0x20);

/* Calls PullEyeBeforeObstacle on every update. */
class ProcessRay2Eye : public ProcessBase {
  public:
    /* 0x801C71C0: there is nothing to forget. */
    virtual void Reset() {}
    /* 0x801C70D8. */
    virtual bool Update(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 &headPoint,
                        const Vector3 &targetPosition);
};
CHECK_SIZEOF(ProcessRay2Eye, 0x4);

/* 0x801C68E8 and 0x801C6EB0: create the process that a request with
 * CameraRequest::FLAG_NO_LOOK_COLLI gets, and the usual one. */
boost::shared_ptr<ProcessBase> CreateProcessDeltaMoveNoLook();
boost::shared_ptr<ProcessBase> CreateProcessRay2Eye();

} // namespace Collision
} // namespace PJSCamera

#endif
