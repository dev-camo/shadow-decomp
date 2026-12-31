/* PJSCamera::CameraModeFixEye (described in CameraModeFixEye.h), USA (GUPE8P)
 * 0x801C0AE0-0x801C0C9C. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFixEye.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Camera/CameraManager.h"

using PJSCamera::CameraModeFixEye;
using PJSCamera::PJSCameraMode;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFixEye::CameraModeFixEye(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex) {
    m_view = m_params.m_viewParam.GetView();
}

CameraModeFixEye::~CameraModeFixEye() {}

void CameraModeFixEye::OnUpdate(float, CameraRequest *) {
    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(m_unitIndex);

    m_view.SetLook(target->m_cameraTargetPos);
    m_view.SetUp(target->m_worldUp);
}

void CameraModeFixEye::OnSwitchOn(CameraRequest *) {}

void CameraModeFixEye::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeFixEye::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFixEye(params, unitIndex);
}

int CameraModeFixEye::GetId() {
    return Mode::FixEye;
}
