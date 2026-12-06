/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804CD340,
 * 0x8053B728, 0x805E8490 in USA (GUPE8P)), matching the original TU layout where AirWingCameraImpl's
 * constructor indexes .data+0xC off the .data base pointer (0x8053B728); this file does not use
 * CharaColliBase directly (same pattern as Meteor.cpp). Revisit when the original inline function
 * behind that RTTI data is found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/AirWingCamera.h"

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkPathFollower_801B42E0.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace {

/* Matching workaround: calling fn_8000A304 through a file-local inline helper leaves
 * boost::shared_ptr<CameraModeUser>::operator->() out of line under -inline level=1 (matching
 * USA (GUPE8P) 0x801B3300 and 0x801B347C; calling fn_8000A304(m_camera.operator->(), &camRot)
 * directly inlines operator->() at both sites and shrinks UpdateCamera from 0x2C8 to 0x2C0 bytes),
 * without adding an inline member to CameraModeUser.h that could shift anonymous symbol numbering
 * in other Matching consumers. Revisit when the original helper on CameraMode is identified. */
inline void SetCameraAngles(SonicteamUSA::System::Camera::CameraMode *mode,
                            const UnkRotation3 &angles) {
    fn_8000A304(mode, &angles);
}

} // namespace

namespace Vehicle {

/* Vehicle::AirWingCameraImpl (class name from RTTI): 0x18-byte implementation owned by
 * AirWingCamera. Registers a CameraModeUser via fn_801CED24 with 0.5f transition params and
 * updates camera position/orientation along the attached path follower. */
class AirWingCameraImpl {
  public:
    AirWingCameraImpl(const Fn8040Vector3 *targetPosition,
                      const UnkPathFollower_801B42E0 *pathFollower);
    ~AirWingCameraImpl();

    void UpdateCamera();
    void OnEnter(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnLeave(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* 0x00 */ const Fn8040Vector3 *m_targetPosition;
    /* 0x04 */ const UnkPathFollower_801B42E0 *m_pathFollower;
    /* 0x08 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x10 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_camera;
};
CHECK_SIZEOF(AirWingCameraImpl, 0x18);

AirWingCameraImpl::AirWingCameraImpl(const Fn8040Vector3 *targetPosition,
                                     const UnkPathFollower_801B42E0 *pathFollower)
    : m_targetPosition(targetPosition), m_pathFollower(pathFollower) {
    m_camera = fn_80009704(0, 0);
    m_camera->field_0xAC = CameraSwitchCallback(boost::bind(&AirWingCameraImpl::OnEnter, this, _1));
    m_camera->m_callback =
        CameraUpdateCallback(boost::bind(&AirWingCameraImpl::OnUpdate, this, _1));
    m_camera->field_0xB8 = CameraSwitchCallback(boost::bind(&AirWingCameraImpl::OnLeave, this, _1));

    UnkCameraParams_8000B31C params(0.5f);
    m_request = fn_801CED24(m_camera, 0, 2, &params, -1, 0, 0);
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<AirWingCameraImpl>
 * out of line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as
 * PlayerShadowMotionHand.cpp and PlayerShadowTarget.cpp). Revisit if a cleaner inline trigger
 * is found. */
#pragma auto_inline on
AirWingCameraImpl::~AirWingCameraImpl() {
    fn_801CEAD4(m_request);
    if (m_camera.get() != 0) {
        m_camera.reset();
    }
}
#pragma auto_inline reset

void AirWingCameraImpl::UpdateCamera() {
    if (m_camera.get() == 0) {
        return;
    }
    if (!m_pathFollower->IsAttached()) {
        return;
    }

    Fn8040Vector3 pathPos;
    Fn8040Vector3 pathForward;
    Fn8040Vector3 pathUp;
    UnkRotation3 camRot(0.0f, 0.0f, 0.0f);
    m_pathFollower->GetPose(&pathPos, &pathForward, &pathUp);
    camRot = fn_8040F364(pathForward, pathUp);

    Fn8040Vector3 offset(0.0f, 0.0f, 75.0f);
    offset = fn_8040D044(offset, camRot.z);
    offset = fn_8040D118(offset, camRot.x);
    offset = fn_8040D0AC(offset, camRot.y);

    Fn8040Vector3 camPos = pathPos + offset;
    fn_8000DB78(m_camera.get(), &camPos);
    SetCameraAngles(m_camera.operator->(), camRot);

    Fn8040Vector3 screenPos = fn_8000F57C(&m_camera.get()->m_points.m_start, m_targetPosition, 0);

    Fn8040Vector3 relPos;
    relPos = *m_targetPosition - pathPos;
    relPos = fn_8040D0AC(relPos, -camRot.y);
    relPos = fn_8040D118(relPos, -camRot.x);
    relPos = fn_8040D044(relPos, -camRot.z);

    Fn8040Vector3 diff = *m_targetPosition - pathPos;
    Fn8040Vector3 parallel;
    Fn8040Vector3 perpendicular;
    fn_8040F990(&parallel, &perpendicular, diff, pathUp);

    float perpFactor = fn_8040CF50(perpendicular) / 250.0f;
    float parallelFactor = fn_8040CF50(parallel) / 250.0f;

    /* The original UpdateCamera (USA (GUPE8P) 0x801B31E4) divides by screenPos.x and screenPos.y
     * without checking for zero (a centered target can place a projected coordinate at 0.0f). It
     * then passes each quotient to fn_8000A980 and only scales the corresponding offset component
     * when 1.0f - fn_8000A980(...) > 0.0f (false for NaN or -inf, leaving the component
     * unscaled). */
    float perpScale = 1.0f - fn_8000A980(perpFactor / screenPos.x);
    float parallelScale = 1.0f - fn_8000A980(parallelFactor / screenPos.y);

    if (perpScale > 0.0f) {
        fn_8040CE38(&perpendicular, perpScale);
    }
    if (parallelScale > 0.0f) {
        fn_8040CE38(&parallel, parallelScale);
    }

    AddVector(&camPos, perpendicular + parallel);
    fn_8000DB78(m_camera.get(), &camPos);
    SetCameraAngles(m_camera.operator->(), camRot);
}

void AirWingCameraImpl::OnEnter(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args) {
    (void)args;
    UpdateCamera();
}

void AirWingCameraImpl::OnLeave(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

void AirWingCameraImpl::OnUpdate(
    SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args) {
    (void)args;
    UpdateCamera();
}

AirWingCamera::AirWingCamera(const Fn8040Vector3 *targetPosition,
                             const UnkPathFollower_801B42E0 *pathFollower)
    : m_impl(new AirWingCameraImpl(targetPosition, pathFollower)) {}

AirWingCamera::~AirWingCamera() {}

} // namespace Vehicle
