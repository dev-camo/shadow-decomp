/* PJSCamera::CameraModeFixEye (described in Game/CameraModeFixEye.h), USA (GUPE8P)
 * 0x801C0AE0-0x801C0C9C. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixEye.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraManager.h"

using PJSCamera::CameraModeFixEye;
using PJSCamera::PJSCameraMode;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

/* Replaces the record at 0x0 with one built from the parameter block. */
CameraModeFixEye::CameraModeFixEye(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex) {
    m_view = m_params.m_viewParam.GetView();
}

CameraModeFixEye::~CameraModeFixEye() {}

/* Sets the look point to the vector at 0x0 of the target information of the mode's unit, and the up
 * direction to its vector at 0x30. */
void CameraModeFixEye::OnUpdate(CameraRequest *, float) {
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
