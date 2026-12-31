/* PJSCamera::CameraModeFixLook (described in CameraModeFixLook.h), USA (GUPE8P)
 * 0x801C0FE0-0x801C1328. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFixLook.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"

using PJSCamera::CameraModeFixLook;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFixLook::CameraModeFixLook(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_behindOffset(60.0f), m_headOffset(0.0f) {
    m_view = m_params.m_viewParam.GetView();
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLook::~CameraModeFixLook() {}

/* The eye is on the line from the look point through the point above the target, behind that point.
 * When the two points are less than 1e-6 apart, Normalize gives the zero vector, and the eye is at
 * the point above the target. */
void CameraModeFixLook::OnUpdate(float, CameraRequest *) {
    SetPoints(m_view.m_eye, m_params.m_viewParam.GetLook());

    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(m_unitIndex);
    Vector3 headPoint(target->m_cameraTargetPos + target->m_worldUp * m_headOffset);
    Vector3 behind(headPoint - m_view.m_look);

    behind.Normalize();
    behind *= m_behindOffset;
    SetPoints(behind + headPoint, m_view.m_look);
    m_view.SetUp(target->m_worldUp);

    if (m_process) {
        m_process->Update(this, headPoint, target->m_cameraTargetPos);
    }
}

/* The collision process depends on the request's flags: none with FLAG_NO_COLLI, a
 * ProcessDeltaMoveNoLook with FLAG_NO_LOOK_COLLI, otherwise a ProcessRay2Eye. */
void CameraModeFixLook::OnSwitchOn(CameraRequest *request) {
    if (request->m_flags & CameraRequest::FLAG_NO_COLLI) {
        m_process.reset();
    } else if (request->m_flags & CameraRequest::FLAG_NO_LOOK_COLLI) {
        m_process = Collision::CreateProcessDeltaMoveNoLook();
    } else {
        m_process = Collision::CreateProcessRay2Eye();
    }
}

void CameraModeFixLook::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeFixLook::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFixLook(params, unitIndex);
}

int CameraModeFixLook::GetId() {
    return Mode::FixLook;
}
