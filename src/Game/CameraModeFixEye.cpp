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

/* Replaces the record at 0x0 with one built from the parameter block. */
CameraModeFixEye::CameraModeFixEye(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1) {
    m_view = m_params.m_viewParam.GetView();
}

CameraModeFixEye::~CameraModeFixEye() {}

/* Sets the look point to the vector at 0x0 of the target information of the unit with the index at
 * 0xA0, and the up direction to its vector at 0x30. */
void CameraModeFixEye::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(field_0xA0);

    m_view.SetLook(target->m_cameraTargetPos);
    m_view.SetUp(target->field_0x30);
}

void CameraModeFixEye::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeFixEye::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixEye::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFixEye(params, arg1);
}

int CameraModeFixEye::UnkSlot0() {
    return 7;
}
