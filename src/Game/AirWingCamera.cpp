/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804CD340,
 * 0x8053B728, 0x805E8490 in USA (GUPE8P)), matching the original TU layout where AirWingCameraImpl's
 * constructor indexes .data+0xC off the .data base pointer (0x8053B728); this file does not use
 * CharaColliBase directly (same pattern as Meteor.cpp). Revisit when the original inline function
 * behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/AirWingCamera.h"

#include "Game/CameraModeUser.h"
#include "Game/CameraUtility.h"
#include "Game/ScreenMode.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/CameraManager.h"
#include "Game/UnkPathFollower_801B42E0.h"
#include "Game/Geometry.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ProjectPosition;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;
namespace ScreenType = SonicteamUSA::System::Camera::ScreenType;

namespace Vehicle {

/* Vehicle::AirWingCameraImpl (class name from RTTI): 0x18-byte implementation owned by
 * AirWingCamera. Registers a CameraModeUser via fn_801CED24 with 0.5f transition params and
 * updates camera position/orientation along the attached path follower. */
class AirWingCameraImpl {
  public:
    AirWingCameraImpl(const Vector3 *targetPosition, const UnkPathFollower_801B42E0 *pathFollower);
    ~AirWingCameraImpl();

    void UpdateCamera();
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnSwitchOff(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* 0x00 */ const Vector3 *m_targetPosition;
    /* 0x04 */ const UnkPathFollower_801B42E0 *m_pathFollower;
    /* 0x08 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x10 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
};
CHECK_SIZEOF(AirWingCameraImpl, 0x18);

AirWingCameraImpl::AirWingCameraImpl(const Vector3 *targetPosition,
                                     const UnkPathFollower_801B42E0 *pathFollower)
    : m_targetPosition(targetPosition), m_pathFollower(pathFollower) {
    m_camera = CreateCameraModeUser(0, 0);
    m_camera->m_switchOnCallback =
        CameraSwitchCallback(boost::bind(&AirWingCameraImpl::OnSwitchOn, this, _1));
    m_camera->m_updateCallback =
        CameraUpdateCallback(boost::bind(&AirWingCameraImpl::OnUpdate, this, _1));
    m_camera->m_switchOffCallback =
        CameraSwitchCallback(boost::bind(&AirWingCameraImpl::OnSwitchOff, this, _1));

    CameraAdjustParam params(0.5f);
    m_request = fn_801CED24(m_camera, 0, 2, &params, -1, 0, 0);
}

AirWingCameraImpl::~AirWingCameraImpl() {
    fn_801CEAD4(m_request);
    if (m_camera.get() != 0) {
        ReleaseCameraModeUser(m_camera);
    }
}

void AirWingCameraImpl::UpdateCamera() {
    if (m_camera.get() == 0) {
        return;
    }
    if (!m_pathFollower->IsAttached()) {
        return;
    }

    Vector3 pathPos;
    Vector3 pathForward;
    Vector3 pathUp;
    Angle3 camRot;
    m_pathFollower->GetPose(&pathPos, &pathForward, &pathUp);
    camRot = ForwardUpToRotationZXY(pathForward, pathUp);

    Vector3 offset(0.0f, 0.0f, 75.0f);
    offset = RotateZ(offset, camRot.z);
    offset = RotateX(offset, camRot.x);
    offset = RotateY(offset, camRot.y);

    Vector3 camPos = pathPos + offset;
    m_camera->SetEye(camPos);
    m_camera->SetAngles(camRot);

    Vector3 screenPos =
        ProjectPosition(m_camera.get()->m_view, *m_targetPosition, ScreenType::Full);

    Vector3 relPos;
    relPos = *m_targetPosition - pathPos;
    relPos = RotateY(relPos, -camRot.y);
    relPos = RotateX(relPos, -camRot.x);
    relPos = RotateZ(relPos, -camRot.z);

    Vector3 diff = *m_targetPosition - pathPos;
    Vector3 parallel;
    Vector3 perpendicular;
    SplitVector(&parallel, &perpendicular, diff, pathUp);

    float perpFactor = perpendicular.Length() / 250.0f;
    float parallelFactor = parallel.Length() / 250.0f;

    /* The original UpdateCamera (USA (GUPE8P) 0x801B31E4) divides by screenPos.x and screenPos.y
     * without checking for zero (a centered target can place a projected coordinate at 0.0f). It
     * then subtracts the absolute value of each quotient from 1.0f and only scales the
     * corresponding offset component when the result is greater than 0.0f (false for NaN or -inf,
     * leaving the component unscaled). */
    float perpScale = 1.0f - std::fabs(perpFactor / screenPos.x);
    float parallelScale = 1.0f - std::fabs(parallelFactor / screenPos.y);

    if (perpScale > 0.0f) {
        perpendicular *= perpScale;
    }
    if (parallelScale > 0.0f) {
        parallel *= parallelScale;
    }

    camPos += perpendicular + parallel;
    m_camera->SetEye(camPos);
    m_camera->SetAngles(camRot);
}

void AirWingCameraImpl::OnSwitchOn(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args) {
    (void)args;
    UpdateCamera();
}

void AirWingCameraImpl::OnSwitchOff(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

void AirWingCameraImpl::OnUpdate(
    SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args) {
    (void)args;
    UpdateCamera();
}

AirWingCamera::AirWingCamera(const Vector3 *targetPosition,
                             const UnkPathFollower_801B42E0 *pathFollower)
    : m_impl(new AirWingCameraImpl(targetPosition, pathFollower)) {}

AirWingCamera::~AirWingCamera() {}

} // namespace Vehicle
