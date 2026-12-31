/* PJSCamera::CameraModeFixLook2 (described in CameraModeFixLook2.h), USA (GUPE8P)
 * 0x801C1328-0x801C1884. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFixLook2.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"

using PJSCamera::CameraModeFixLook2;
using PJSCamera::FixLook2Impl;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraTargetInfo;
using SonicteamUSA::System::Camera::g_defaultEye;
using SonicteamUSA::System::Camera::g_defaultLook;

static const float s_defaultBehindOffset = MetersToUnits(6.0f);
static const float s_defaultHeadOffset = MetersToUnits(1.0f);

FixLook2Impl::FixLook2Impl()
    : m_behindOffset1(s_defaultBehindOffset), m_headOffset1(s_defaultHeadOffset),
      m_behindOffset2(s_defaultBehindOffset), m_headOffset2(s_defaultHeadOffset),
      m_eye2(g_defaultEye), m_look2(g_defaultLook), m_currentRate(0.0f) {}

CameraModeFixLook2::CameraModeFixLook2(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_impl(new FixLook2Impl) {
    m_view = m_params.m_viewParam.GetView();
    m_impl->m_behindOffset1 = m_params.m_float[0];
    m_impl->m_headOffset1 = m_params.m_float[1];
    m_impl->m_behindOffset2 = m_params.m_float[2];
    m_impl->m_headOffset2 = m_params.m_float[3];
    m_impl->m_eye2 = m_params.GetExtraEye();
    m_impl->m_look2 = m_params.GetExtraLook();
}

CameraModeFixLook2::~CameraModeFixLook2() {}

/* The camera stands on the line from the look point through the point above the target, behind that
 * point. When the two points are less than 1e-6 apart, Normalize gives the zero vector, and the
 * camera is at the point above the target. A rate that is not a number passes both limits. */
void CameraModeFixLook2::OnUpdate(float, CameraRequest *) {
    const CameraTargetInfo *target = CameraManager::Instance()->GetTargetInfo(m_unitIndex);
    const Vector3 &eye1 = m_params.m_viewParam.GetEye();
    const Vector3 &look1 = m_params.m_viewParam.GetLook();
    const Vector3 &eye2 = m_impl->m_eye2;
    const Vector3 &look2 = m_impl->m_look2;
    Line line(eye1, eye2);
    float rate;

    GetClosestPointOnSegment(&rate, &line, &target->m_cameraTargetPos);
    if (rate < 0.0f) {
        rate = 0.0f;
    } else if (rate > 1.0f) {
        rate = 1.0f;
    }

    Vector3 look((look2 - look1) * rate + look1);

    m_view.SetLook(look);

    float headOffset =
        m_impl->m_headOffset1 + (m_impl->m_headOffset2 - m_impl->m_headOffset1) * rate;
    float behindOffset =
        m_impl->m_behindOffset1 + (m_impl->m_behindOffset2 - m_impl->m_behindOffset1) * rate;
    Vector3 headPoint(target->m_cameraTargetPos + target->m_worldUp * headOffset);
    Vector3 behind(headPoint - look);

    behind.Normalize();
    behind *= behindOffset;
    SetPoints(headPoint + behind, m_view.m_look);
    m_view.SetUp(target->m_worldUp);

    if (m_process) {
        m_process->Update(this, headPoint, target->m_cameraTargetPos);
    }

    m_impl->m_currentRate = rate;
}

/* The collision process depends on the request's flags: none with FLAG_NO_COLLI, a
 * ProcessDeltaMoveNoLook with FLAG_NO_LOOK_COLLI, otherwise a ProcessRay2Eye. */
void CameraModeFixLook2::OnSwitchOn(CameraRequest *request) {
    if (request->m_flags & CameraRequest::FLAG_NO_COLLI) {
        m_process.reset();
    } else if (request->m_flags & CameraRequest::FLAG_NO_LOOK_COLLI) {
        m_process = Collision::CreateProcessDeltaMoveNoLook();
    } else {
        m_process = Collision::CreateProcessRay2Eye();
    }
}

void CameraModeFixLook2::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeFixLook2::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFixLook2(params, unitIndex);
}

int CameraModeFixLook2::GetId() {
    return Mode::FixLook2;
}
