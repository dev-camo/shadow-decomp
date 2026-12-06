#ifndef GAME_AIRWINGCAMERA_H
#define GAME_AIRWINGCAMERA_H

#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

class UnkPathFollower_801B42E0;

namespace Vehicle {

class AirWingCameraImpl;

/* Vehicle::AirWingCamera (name inferred from its implementation class Vehicle::AirWingCameraImpl,
 * named by RTTI): Pimpl wrapper owning the AirWing path-following camera (USA (GUPE8P)
 * 0x801B308C..0x801B4204).
 *
 * Preconditions and lifetime:
 * - targetPosition and pathFollower passed to the constructor are stored as raw borrowed pointers
 *   and dereferenced in camera enter/update callbacks without null checks (pathFollower on every
 *   callback entry, targetPosition whenever pathFollower->IsAttached() is true); both must remain
 *   non-null and alive while registered camera callbacks can fire. Enter and update also require
 *   an initialized pathFollower whose attachment and populated pose remain valid from IsAttached()
 *   through GetPose() (if the attachment disappears between those calls, GetPose() leaves its
 *   stack outputs unset).
 * - The outer constructor stores the result of new AirWingCameraImpl(...) in m_impl without
 *   dereferencing it (a null allocation leaves m_impl empty and skips AirWingCameraImpl's
 *   constructor). Inside AirWingCameraImpl's constructor, CameraModeUser creation
 *   (fn_80009704(0, 0)) must succeed because its result is dereferenced unchecked to install the
 *   callbacks.
 * - The constructor binds raw `this` pointers to AirWingCameraImpl::OnEnter/OnUpdate/OnLeave on
 *   the owned CameraModeUser. The destructor cancels the ExternalCameraRequest (fn_801CEAD4) and
 *   resets m_camera, so nothing may retain m_camera or invoke those callbacks after destruction. */
class AirWingCamera {
  public:
    AirWingCamera(const Fn8040Vector3 *targetPosition,
                  const UnkPathFollower_801B42E0 *pathFollower);
    ~AirWingCamera();

  private:
    /* Copying is disabled: owns a scoped_ptr to the camera implementation. Declared and not
     * defined. */
    AirWingCamera(const AirWingCamera &);
    AirWingCamera &operator=(const AirWingCamera &);

    /* 0x0 */ boost::scoped_ptr<AirWingCameraImpl> m_impl;
};
CHECK_SIZEOF(AirWingCamera, 0x4);

} // namespace Vehicle

#endif
