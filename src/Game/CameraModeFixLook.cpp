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
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFixLook::CameraModeFixLook(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_behindOffset(60.0f), m_headOffset(0.0f) {
    m_view = m_params.m_viewParam.GetView();
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLook::~CameraModeFixLook() {}

/* Takes the look point from the mode's copy of the parameter block. The target point is the vector
 * at 0x0 of the target information of the mode's unit plus its vector at 0x30 times m_headOffset;
 * the eye is the target point plus m_behindOffset times the unit direction from the look point to
 * the target point. When the target point is less than 1e-6 from the look point, Vector3::Normalize
 * sets the direction to the zero vector and the eye is the target point (for a finite
 * m_behindOffset). Then sets the up direction to the information's vector at 0x30 and, when the
 * shared pointer to the collision process is not null, runs the process with the target point and
 * the information's vector at 0x0. */
void CameraModeFixLook::OnUpdate(CameraRequest *, float) {
    SetPoints(m_view.m_eye, m_params.m_viewParam.GetLook());

    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(m_unitIndex);
    Vector3 point(target->m_cameraTargetPos + target->m_worldUp * m_headOffset);
    Vector3 offset(point - m_view.m_look);

    offset.Normalize();
    offset *= m_behindOffset;
    SetPoints(offset + point, m_view.m_look);
    m_view.SetUp(target->m_worldUp);

    if (m_process) {
        m_process->Update(this, point, target->m_cameraTargetPos);
    }
}

/* The collision process depends on the request's flags: none with FLAG_NO_COLLI, a
 * ProcessDeltaMoveNoLook with FLAG_NO_LOOK_COLLI, otherwise a ProcessRay2Eye. When the allocation
 * of a process fails, m_process holds a null pointer and OnUpdate runs none. */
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
