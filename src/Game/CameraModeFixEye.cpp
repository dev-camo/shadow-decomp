/* PJSCamera::CameraModeFixEye (described in Game/CameraModeFixEye.h), USA (GUPE8P)
 * 0x801C0AE0-0x801C0C9C. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixEye.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/UnkManager_80009548.h"

using PJSCamera::CameraModeFixEye;
using PJSCamera::PJSCameraMode;
using SonicteamUSA::System::Camera::CameraMode;

/* Replaces the record at 0x0 with one built from the parameter block. */
CameraModeFixEye::CameraModeFixEye(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1) {
    m_points = fn_8000B3B4(m_params);
}

CameraModeFixEye::~CameraModeFixEye() {}

PJSCamera::PJSCameraTargetInfo *fn_801C0B98(UnkManager_80009548 *manager, int index) {
    /* The PJS camera factory creates the units' target information as PJSCameraTargetInfo. */
    return static_cast<PJSCamera::PJSCameraTargetInfo *>(fn_8000D0F0(manager, index)->field_0xF4);
}

/* Passes the start point and the vector at 0x0 of the object that fn_801C0B98 returns for the
 * index at 0xA0 to fn_8000A5D4 (the start point stays), then that object's vector at 0x30 to
 * fn_8000ACE4. */
void CameraModeFixEye::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    PJSCamera::PJSCameraTargetInfo *target =
        fn_801C0B98(UnkManager_80009548::Instance(), field_0xA0);

    fn_8000A5D4(&m_points, &m_points.m_start, &target->field_0x0);
    fn_8000ACE4(&m_points, target->field_0x30);
}

void CameraModeFixEye::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeFixEye::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixEye::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeFixEye(params, arg1);
}

int CameraModeFixEye::UnkSlot0() {
    return 7;
}
