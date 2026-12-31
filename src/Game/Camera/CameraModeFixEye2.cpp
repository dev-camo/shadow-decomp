/* PJSCamera::CameraModeFixEye2 (described in CameraModeFixEye2.h), USA (GUPE8P)
 * 0x801C0C9C-0x801C0FE0. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFixEye2.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"

using PJSCamera::CameraModeFixEye2;
using PJSCamera::FixEye2Impl;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraTargetInfo;
using SonicteamUSA::System::Camera::g_defaultEye;

FixEye2Impl::FixEye2Impl() : m_eye1(g_defaultEye), m_eye2(g_defaultEye), m_currentRate(0.0f) {}

CameraModeFixEye2::CameraModeFixEye2(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_impl(new FixEye2Impl) {
    m_view = m_params.m_viewParam.GetView();
    m_impl->m_eye1 = m_params.m_viewParam.GetEye();
    m_impl->m_eye2 = m_params.GetExtraEye();
}

CameraModeFixEye2::~CameraModeFixEye2() {}

/* When the two eyes are less than 0.01 apart, GetClosestPointOnSegment gives the rate 1, and the
 * camera is at m_eye2. */
void CameraModeFixEye2::OnUpdate(float, CameraRequest *) {
    const CameraTargetInfo *target = CameraManager::Instance()->GetTargetInfo(m_unitIndex);
    Line line(m_impl->m_eye1, m_impl->m_eye2);
    float rate;
    Vector3 eye;

    eye = GetClosestPointOnSegment(&rate, &line, &target->m_cameraTargetPos);
    if (rate < 0.0f) {
        rate = 0.0f;
    } else if (rate > 1.0f) {
        rate = 1.0f;
    }

    m_view.SetPoints(eye, target->m_cameraTargetPos);
    m_view.SetUp(target->m_worldUp);
    m_impl->m_currentRate = rate;
}

void CameraModeFixEye2::OnSwitchOn(CameraRequest *) {}

void CameraModeFixEye2::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeFixEye2::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFixEye2(params, unitIndex);
}

int CameraModeFixEye2::GetId() {
    return Mode::FixEye2;
}
