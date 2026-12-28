/* PJSCamera::CameraModeFixLookChar (described in Game/CameraModeFixLookChar.h), USA (GUPE8P)
 * 0x801FA710-0x801FAAA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLookChar.h"
#include "Game/CameraRequest.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using PJSCamera::CameraModeFixLookChar;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

/* Initialises m_behindOffset to 60 and m_headOffset to 0, replaces the record at 0x0 with one built
 * from the mode's copy of the parameter block, then sets m_behindOffset and m_headOffset to the
 * first two of that copy's m_float. */
CameraModeFixLookChar::CameraModeFixLookChar(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_behindOffset(60.0f), m_headOffset(0.0f),
      m_offset(g_zeroVector) {
    m_view = m_params.m_viewParam.GetView();
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLookChar::~CameraModeFixLookChar() {}

/* Does nothing unless m_target locks to a non-null character info. Then the look point is that
 * character info's position plus m_offset rotated by its rotation (RotateVector, in its rotate
 * order), and is set with the current eye. Then, only when the character info that
 * PlayerManager::GetPlayerByUser returns for the mode's m_unitIndex locks to a non-null pointer:
 * the target point is that character info's position with m_headOffset added to its y; the eye is
 * the target point moved m_behindOffset further along the direction from the look point to the
 * target point (the scale divides by the distance between them with no check for 0), and is set
 * with the look point; and the collision process, when the shared pointer to it is not null, is run
 * with the target point and the second character info's position. */
void CameraModeFixLookChar::OnUpdate(CameraRequest *, float) {
    boost::shared_ptr<CharInfo> owner(m_target.lock());

    if (owner) {
        Vector3 look(owner->m_position +
                     RotateVector(m_offset, &owner->m_rotation, owner->m_rotateOrder));

        m_view.SetLook(look);

        boost::shared_ptr<CharInfo> character(
            PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock());

        if (character) {
            Vector3 offset;
            Vector3 target(character->m_position);

            target.y += m_headOffset;
            offset = target - look;

            float distance = offset.Length();

            offset *= (distance + m_behindOffset) / distance;

            SetPoints(offset + look, m_view.m_look);

            if (m_process) {
                m_process->Update(this, target, character->m_position);
            }
        }
    }
}

/* The collision process depends on the request's flags: none with FLAG_NO_COLLI, a
 * ProcessDeltaMoveNoLook with FLAG_NO_LOOK_COLLI, otherwise a ProcessRay2Eye. When the allocation
 * of a process fails, m_process holds a null pointer and OnUpdate runs none. */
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
