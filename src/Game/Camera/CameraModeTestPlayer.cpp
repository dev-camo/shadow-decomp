/* PJSCamera::CameraModeTestPlayer (described in CameraModeTestPlayer.h), USA (GUPE8P)
 * 0x801C6068-0x801C64AC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeTestPlayer.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeTestPlayer;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeTestPlayer::~CameraModeTestPlayer() {}

/* Does nothing without a character for the player of the camera unit. Otherwise it turns the eye
 * around the character by twice the values of the first pad's second stick in degrees, with a pitch
 * of at least -89.9 degrees. The eye then stays 0 to 2 metres above the character and, seen from
 * above, 1.5 to 12 metres away. Nearer than 2.5 metres its greatest height falls, to 1 metre at 1.5
 * metres. The look point is the character's position, up to rounding.
 *
 * A distance below 1.5 metres is scaled up without a test for 0. */
void CameraModeTestPlayer::OnUpdate(float, CameraRequest *) {
    boost::shared_ptr<CharInfo> character;

    character = PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    if (character) {
        Vector3 eye(m_view.m_eye);
        Vector3 target(character->m_position);
        float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
        float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);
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

        float distance = flat.Length();
        float height = eye.y - target.y;

        if (height > MetersToUnits(2.0f)) {
            height = MetersToUnits(2.0f);
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        if (distance > MetersToUnits(12.0f)) {
            flat = flat * MetersToUnits(12.0f) * (1.0f / distance);
            eye.x = flat.x + target.x;
            eye.z = flat.z + target.z;
        } else if (distance < MetersToUnits(2.5f)) {
            if (distance < MetersToUnits(1.5f)) {
                flat = flat * MetersToUnits(1.5f) * (1.0f / distance);
                eye.x = flat.x + target.x;
                eye.z = flat.z + target.z;
                distance = MetersToUnits(1.5f);
            }

            float maxHeight = MetersToUnits(1.0f) + MetersToUnits(1.0f) *
                                                        (distance - MetersToUnits(1.5f)) /
                                                        MetersToUnits(1.0f);

            if (height > maxHeight) {
                height = maxHeight;
            }
        }

        flat.y = height;
        eye.y = target.y + flat.y;
        m_view.SetPoints(eye, eye - flat);
    }
}

/* A request with an adjuster starts with the view of camera unit 0. */
void CameraModeTestPlayer::OnSwitchOn(CameraRequest *request) {
    if (request->m_adjustId != Adjust::None) {
        m_view.SetPoints(CameraManager::Instance()->GetView(0));
    }
}

void CameraModeTestPlayer::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeTestPlayer::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeTestPlayer(params, unitIndex);
}

int CameraModeTestPlayer::GetId() {
    return Mode::TestPlayer;
}
