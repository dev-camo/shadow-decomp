/* PJSCamera::CameraModeTestPlayerNoRot (described in CameraModeTestPlayerNoRot.h), USA
 * (GUPE8P) 0x801C64AC-0x801C68E8. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeTestPlayerNoRot.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeTestPlayerNoRot;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeTestPlayerNoRot::CameraModeTestPlayerNoRot(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex) {}

CameraModeTestPlayerNoRot::~CameraModeTestPlayerNoRot() {}

/* Does nothing without a character for the player of the camera unit. Otherwise it places the eye
 * by m_eyeOffset and turns it around the character by twice the values of the first pad's second
 * stick in degrees, with a pitch of at least -89.9 degrees. The eye stays 0 to 60 above the
 * character. The look point is the character's position, up to rounding.
 *
 * m_eyeOffset has no value yet when OnSwitchOn found no character. OnSwitchOn looks for another
 * one: that of g_player1Id (0x801C6594-0x801C659C store its result). The original also copies the
 * identity matrix (0x801C668C) and computes the horizontal distance (0x801C67A4), and uses
 * neither. */
void CameraModeTestPlayerNoRot::OnUpdate(float, CameraRequest *) {
    boost::shared_ptr<CharInfo> character;

    character = PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    if (character) {
        Vector3 eye(m_view.GetEye());
        Vector3 target(character->m_position);

        eye = target + m_eyeOffset;

        float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
        float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);
        Matrix34 matrix(g_identityMatrix);
        Vector3 offset(eye - target);
        Angle3 angles;

        GetAngleXY(offset, &angles.x, &angles.y);

        float pitch = angles.x + DegreesToRadians(2.0f * turnX);
        float yaw = angles.y + DegreesToRadians(2.0f * turnY);

        if (pitch < DegreesToRadians(-89.9f)) {
            pitch = DegreesToRadians(-89.9f);
        }

        Vector3 rotated(0.0f, 0.0f, offset.Length());

        rotated = RotateX(rotated, pitch);
        rotated = RotateY(rotated, yaw);
        eye = rotated + target;

        Vector3 flat(eye - target);

        flat.y = 0.0f;
        flat.Length();

        float height = eye.y - target.y;

        if (height > 60.0f) {
            height = 60.0f;
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        flat.y = height;
        eye.y = target.y + flat.y;
        m_view.SetPoints(eye, eye - flat);
        m_eyeOffset = eye - target;
    }
}

/* Starts with the view of camera unit 0, if there is a character for g_player1Id. */
void CameraModeTestPlayerNoRot::OnSwitchOn(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        m_view.SetPoints(CameraManager::Instance()->GetView(0));
        m_eyeOffset = m_view.GetEye() - character->m_position;
    }
}

void CameraModeTestPlayerNoRot::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeTestPlayerNoRot::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeTestPlayerNoRot(params, unitIndex);
}

int CameraModeTestPlayerNoRot::GetId() {
    return Mode::TestPlayerNoRot;
}
