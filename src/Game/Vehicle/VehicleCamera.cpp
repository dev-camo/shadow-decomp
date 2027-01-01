/* Vehicle::TVehicleCamera (class name and behaviour in the header). File name inferred from the
 * class, without its T (see VehicleCar.cpp). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Vehicle/VehicleCamera.h"

#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraModeUser;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;

namespace Vehicle {

TVehicleCamera::TVehicleCamera(const Vector3 *position, const Angle3 *rotation,
                               const Vector3 *offset) {
    m_camera = CreateCameraModeUser(0, 0);
    m_camera->m_switchOnCallback =
        CameraSwitchCallback(boost::bind(&TVehicleCamera::OnSwitchOn, this, _1));
    m_camera->m_updateCallback =
        CameraUpdateCallback(boost::bind(&TVehicleCamera::OnUpdate, this, _1));
    m_camera->m_switchOffCallback =
        CameraSwitchCallback(boost::bind(&TVehicleCamera::OnSwitchOff, this, _1));
    m_request = CreateExternalCameraRequest(m_camera, 0, PJSCamera::Adjust::None, 0,
                                            PJSCamera::Adjust::Void, 0, 0);

    m_target.m_position = position;
    m_target.m_rotation = rotation;
    m_target.m_offset = *offset;
    m_distance = offset->Length();
    m_first = true;
    m_collision = PJSCamera::Collision::CreateProcessRay2Eye();
}

TVehicleCamera::~TVehicleCamera() {
    ReleaseExternalCameraRequest(m_request);
    ReleaseCameraModeUser(m_camera);
}

void TVehicleCamera::OnSwitchOn(CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

void TVehicleCamera::OnSwitchOff(CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

/* Weight of the target point in the blend with the previous camera position (name inferred).
 * OnUpdate applies it after the first update, before normalizing the direction from the car. */
static float s_followWeight = 0.025f;

void TVehicleCamera::OnUpdate(CameraModeUser::UpdateEventArgs &args) {
    (void)args;

    Vector3 offset(RotateY(m_target.m_offset, m_target.m_rotation->y));
    offset = RotateX(offset, m_target.m_rotation->x);
    offset = RotateZ(offset, m_target.m_rotation->z);
    Vector3 target(offset + *m_target.m_position);

    if (m_first) {
        m_cameraPosition = target;
        m_first = false;
    } else {
        /* The original assigns the sum to a declared vector (the assignment at 0x801B788C)
         * where it copy-constructs the other two. */
        Vector3 moved;
        moved = target * s_followWeight + m_cameraPosition * (1.0f - s_followWeight);
        /* Vector3::Normalized returns the zero vector for a direction shorter than 1e-6, which puts
         * the camera on the position itself. */
        Vector3 direction(moved - *m_target.m_position);
        m_cameraPosition = *m_target.m_position + direction.Normalized() * m_distance;
    }

    m_camera->SetPoints(m_cameraPosition, *m_target.m_position);
    /* The process runs only when the pointer holds one (it is tested; the constructor sets it). */
    if (m_collision) {
        m_collision->Update(m_camera.get(), *m_target.m_position, m_cameraPosition);
    }
}

} // namespace Vehicle
