#ifndef GAME_TVEHICLECAMERA_H
#define GAME_TVEHICLECAMERA_H

#include "Game/CameraModeUser.h"
#include "Game/fn_8040_vector_types.h"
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
 * The car code creates it (0x801BEEF8) with pointers to the words at 0x2A8 and 0x14 of the object
 * it is working on and a vector from its vehicle type's table (meanings inferred from this file:
 * a position, three rotation angles and an offset). Every update rotates the offset about y, x
 * and z by the angles and adds it to the position, moves the camera 2.5% of the way from where it
 * was towards that point (the first update puts it there at once), puts it back at the offset's
 * length from the position along that direction, and passes it to the camera mode and to the
 * collision process.
 * The constructor binds the raw this pointer into three callbacks of the camera mode before it
 * stores the target, so the mode must not call OnUpdate before the constructor returns; the
 * destructor withdraws the camera request and resets the camera mode, but does not remove the
 * callbacks, so nothing may keep the mode or call them afterwards. fn_80009704 must return a
 * camera mode: its result is dereferenced unchecked. */
class TVehicleCamera {
  public:
    /* position and rotation are borrowed and read on every update without a check: they must
     * stay valid while the camera mode can call OnUpdate. offset must be valid during the
     * constructor only (it is copied). */
    TVehicleCamera(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                   const Fn8040Vector3 *offset);
    ~TVehicleCamera();

    /* The camera mode's enter (0x801B7948), leave (0x801B7944) and update (0x801B7790) callbacks
     * (names inferred, as in AirWingCamera.cpp). Enter and leave do nothing. */
    void OnEnter(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnLeave(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* The values of the constructor's three arguments (placeholder name after the out-of-line
     * copy of its implicit constructor, 0x801B85BC, which the constructor calls on this member).
     * That copy shows that a member with an inline constructor starts at 0x18 and contains the
     * vector at 0x20: its implicit constructor calls the vector's inline constructor, so at this
     * game's inline depth of one it is not expanded and is emitted empty. Where it ends is not
     * shown by the bytes (measured: ending it at 0x2C, 0x34 or 0x40 gives the same code); that it
     * holds exactly these three members is inferred. */
    struct UnkTarget_801B85BC {
        /* Read on every update without a check (see the constructor). */
        /* 0x0 */ const Fn8040Vector3 *m_position;
        /* 0x4 */ const UnkRotation3 *m_rotation;
        /* 0x8 */ Fn8040Vector3 m_offset;
    };

    /* 0x00 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x08 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
    /* 0x10 */ boost::shared_ptr<PJSCamera::Collision::ProcessBase> m_collision;
    /* 0x18 */ UnkTarget_801B85BC m_target;
    /* The length of m_target.m_offset (name inferred). */
    /* 0x2C */ float m_distance;
    /* Set by the constructor; the first update places the camera without moving it there
     * gradually and clears it (name inferred). */
    /* 0x30 */ bool m_first;
    /* 0x34 */ Fn8040Vector3 m_cameraPosition;
};
CHECK_SIZEOF(Vehicle::TVehicleCamera::UnkTarget_801B85BC, 0x14);
CHECK_SIZEOF(Vehicle::TVehicleCamera, 0x40);

} // namespace Vehicle

#endif
