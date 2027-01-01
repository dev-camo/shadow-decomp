#ifndef GAME_VEHICLE_VEHICLECAMERA_H
#define GAME_VEHICLE_VEHICLECAMERA_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {
class ExternalCameraRequest;
namespace Collision {
class ProcessBase;
} // namespace Collision
} // namespace PJSCamera

namespace Vehicle {

/* Vehicle::TVehicleCamera (class name from the type names of the boost::bind objects its
 * constructor makes, USA (GUPE8P) 0x804CD924 and 0x804CDA00): the camera that follows a vehicle.
 * TVehicleCarMove::ChangeState creates it at 0x801BEEF8 when a driver takes control. The camera
 * borrows m_info.m_cameraPosition and m_bodies[0].m_rotation and copies the car's cameraOffset.
 * TVehicleCarMove::UpdateModels adds cameraHeight to the body position along the world Y axis.
 *
 * The constructor creates a camera mode user, installs the enter, update and leave callbacks
 * with the raw this pointer and requests the mode (PJSCamera::CreateExternalCameraRequest).
 * It dereferences the result of CreateCameraModeUser unchecked. m_request stays empty when
 * the mode's unit has no stage camera manager. The destructor releases the request when it still
 * exists, and then this object's reference to the mode. It does not remove the callbacks: whatever
 * still holds the mode must not call them after the destructor. The callbacks are installed before
 * the target is stored, so the mode must not call OnUpdate before the constructor returns. Update:
 * the first update after construction takes the target point (the offset rotated about y, x and z
 * by the angles, added to the position) as the camera position. Later updates move the camera
 * position 2.5% of the way towards the target point, then put it back at the offset's length from
 * the position along the resulting direction; when that direction is shorter than 1e-6,
 * Vector3::Normalized returns the zero vector and the camera position becomes the position itself.
 * The update then passes the camera position and the position to the mode (SetPoints) and, only
 * when m_collision holds a process, runs that process after SetPoints. */
class TVehicleCamera {
  public:
    /* position and rotation are borrowed and read on every update without a check: they must
     * stay valid while the camera mode can call OnUpdate. offset must be valid during the
     * constructor only (it is copied). */
    TVehicleCamera(const Vector3 *position, const Angle3 *rotation, const Vector3 *offset);
    ~TVehicleCamera();

    /* The camera mode's enter (0x801B7948), leave (0x801B7944) and update (0x801B7790) callbacks
     * (names inferred, as in AirWingCamera.cpp). Enter and leave do nothing. */
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnSwitchOff(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* The car supplies the point to follow, the angles and the camera offset (name inferred).
     * Matching workaround: TVehicleCamera's constructor calls an empty function at 0x801B85BC
     * with this + 0x18 (0x801B8004). A member here that contains the vector at 0x20 produces
     * this call to its implicit constructor at the game's inline depth of one. Keeping the
     * three fields directly in TVehicleCamera loses the call and its argument setup.
     * The three inputs end at 0x2C. Extending the member to 0x30, 0x34 or 0x40 gives the same
     * code. Revisit the inferred boundary if another file shows the layout of this type. */
    struct Target {
        /* Read on every update without a check (see the constructor). */
        /* 0x0 */ const Vector3 *m_position;
        /* 0x4 */ const Angle3 *m_rotation;
        /* 0x8 */ Vector3 m_offset;
    };

    /* 0x00 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x08 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* 0x10 */ boost::shared_ptr<PJSCamera::Collision::ProcessBase> m_collision;
    /* 0x18 */ Target m_target;
    /* The length of m_target.m_offset (name inferred). */
    /* 0x2C */ float m_distance;
    /* Set by the constructor; the first update places the camera without moving it there
     * gradually and clears it (name inferred). */
    /* 0x30 */ bool m_first;
    /* 0x34 */ Vector3 m_cameraPosition;
};
CHECK_SIZEOF_GC(Vehicle::TVehicleCamera::Target, 0x14);
CHECK_SIZEOF_GC(Vehicle::TVehicleCamera, 0x40);
CHECK_SIZEOF_PS2(Vehicle::TVehicleCamera, 0x60);

} // namespace Vehicle

#endif
