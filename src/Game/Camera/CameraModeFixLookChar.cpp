/* PJSCamera::CameraModeFixLookChar (described in CameraModeFixLookChar.h), USA (GUPE8P)
 * 0x801FA710-0x801FAAA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFixLookChar.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using PJSCamera::CameraModeFixLookChar;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFixLookChar::CameraModeFixLookChar(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_behindOffset(60.0f), m_headOffset(0.0f),
      m_offset(g_zeroVector) {
    m_view = m_params.m_viewParam.GetView();
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLookChar::~CameraModeFixLookChar() {}

/* The eye is on the line from the look point through the point above the player, behind that point.
 * The scale divides by the distance between the two points without a test for 0. */
void CameraModeFixLookChar::OnUpdate(float, CameraRequest *) {
    boost::shared_ptr<CharInfo> target(m_target.lock());

    if (target) {
        Vector3 look(target->m_position +
                     RotateVector(m_offset, &target->m_rotation, target->m_rotateOrder));

        m_view.SetLook(look);

        boost::shared_ptr<CharInfo> player(
            PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock());

        if (player) {
            Vector3 lookToEye;
            Vector3 headPoint(player->m_position);

            headPoint.y += m_headOffset;
            lookToEye = headPoint - look;

            float distance = lookToEye.Length();

            lookToEye *= (distance + m_behindOffset) / distance;

            SetPoints(lookToEye + look, m_view.m_look);

            if (m_process) {
                m_process->Update(this, headPoint, player->m_position);
            }
        }
    }
}

/* The collision process depends on the request's flags: none with FLAG_NO_COLLI, a
 * ProcessDeltaMoveNoLook with FLAG_NO_LOOK_COLLI, otherwise a ProcessRay2Eye. */
void CameraModeFixLookChar::OnSwitchOn(CameraRequest *request) {
    if (request->m_flags & CameraRequest::FLAG_NO_COLLI) {
        m_process.reset();
    } else if (request->m_flags & CameraRequest::FLAG_NO_LOOK_COLLI) {
        m_process = Collision::CreateProcessDeltaMoveNoLook();
    } else {
        m_process = Collision::CreateProcessRay2Eye();
    }
}

void CameraModeFixLookChar::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeFixLookChar::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFixLookChar(params, unitIndex);
}

int CameraModeFixLookChar::GetId() {
    return Mode::FixLookChar;
}
