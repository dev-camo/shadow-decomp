/* PJSCamera::CameraModeFixLook (described in Game/CameraModeFixLook.h), USA (GUPE8P)
 * 0x801C0FE0-0x801C1328. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLook.h"
#include "Game/CameraRequest.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"

using PJSCamera::CameraModeFixLook;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;

CameraModeFixLook::CameraModeFixLook(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1), m_behindOffset(60.0f), m_headOffset(0.0f) {
    m_points = fn_8000B3B4(m_params);
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLook::~CameraModeFixLook() {}

/* Sets the end point to the look point of the mode's copy of the parameter block. The target point
 * is the vector at 0x0 of the target information of the unit with the index at 0xA0 plus its vector
 * at 0x30 times m_headOffset; the start point is the target point plus m_behindOffset times the
 * unit direction from the end point to the target point. When the target point is less than 1e-6
 * from the end point, Vector3::Normalize sets the direction to the zero vector and the start point
 * is the target point (for a finite m_behindOffset). Then sets the up direction to the
 * information's vector at 0x30 and, when the shared pointer to the collision process is not null,
 * runs the process with the target point and the information's vector at 0x0. */
void CameraModeFixLook::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    SetPoints(m_points.m_start, fn_8000B37C(&m_params));

    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(field_0xA0);
    Vector3 point(target->m_cameraTargetPos + target->field_0x30 * m_headOffset);
    Vector3 offset(point - m_points.m_end);

    offset.Normalize();
    offset *= m_behindOffset;
    SetPoints(offset + point, m_points.m_end);
    m_points.SetUp(target->field_0x30);

    if (m_process) {
        m_process->UnkSlot1(this, &point, &target->m_cameraTargetPos);
    }
}

/* With bit 0x4 of the entry's flags set, empties the shared pointer to the collision process;
 * otherwise assigns it the shared pointer that fn_801C68E8 returns when bit 0x8 is set, or that
 * fn_801C6EB0 returns when it is clear. These factories allocate a ProcessDeltaMoveNoLook and a
 * ProcessRay2Eye; when the allocation fails they skip the constructor and return a shared pointer
 * to null (USA 0x801C6908, 0x801C6ED0), and UnkSlot1 then runs no process. */
void CameraModeFixLook::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    if (entry->field_0x14 & 0x4) {
        m_process.reset();
    } else if (entry->field_0x14 & 0x8) {
        m_process = fn_801C68E8();
    } else {
        m_process = fn_801C6EB0();
    }
}

void CameraModeFixLook::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixLook::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFixLook(params, arg1);
}

int CameraModeFixLook::UnkSlot0() {
    return 8;
}
