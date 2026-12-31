/* PJSCamera::CameraModeFree (described in CameraModeFree.h), USA (GUPE8P)
 * 0x801C1884-0x801C1D98. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeFree.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::CameraModeFree;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFree::~CameraModeFree() {}

/* By the first pad:
 * - The first stick moves the camera over the ground, as seen from the camera. L moves it up and R
 *   down.
 * - X makes it five times as fast. Above 62.5 the speed starts again at 0.1.
 * - The second stick turns the camera around the eye, by twice the stick's values in degrees.
 * - L3 and R3 roll it by 0.25 degrees in an update, and both together set the roll to 0. The
 *   GameCube's pad has neither.
 *
 * cos and sin are the double functions, as in the original (bl cos, bl sin and frsp at 0x801C1B3C
 * to 0x801C1B4C); cosf and sinf expand to the same calls but colour the registers differently
 * (measured). cosine and sine are declared before the test: declared inside its block, cosine and
 * the angle get each other's registers (measured). */
void CameraModeFree::OnUpdate(float, CameraRequest *) {
    float moveX = GamePeripheralSingleton::Instance()->GetStickX(0);
    float moveZ = GamePeripheralSingleton::Instance()->GetStickY(0);
    float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
    float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);

    if (GamePeripheralSingleton::Instance()->IsPressed(0, PadState::BUTTON_X)) {
        m_moveSpeed *= 5.0f;
        if (m_moveSpeed > 62.5f) {
            m_moveSpeed = 0.1f;
        }
    }

    float yaw = m_view.GetAngles().y;
    Vector3 move;
    float cosine;
    float sine;

    move.Clear();
    if (moveX != 0.0f || moveZ != 0.0f) {
        float angle = -yaw;

        cosine = cosf(angle);
        sine = sinf(angle);

        move.x += m_moveSpeed * (cosine * moveX - sine * moveZ);
        move.z += m_moveSpeed * (sine * moveX + cosine * moveZ);
    }

    if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_L)) {
        move.y += m_moveSpeed;
    } else if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_R)) {
        move.y -= m_moveSpeed;
    }

    m_view.Move(move);

    Angle3 angles = m_view.GetAngles();

    if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_L3) &&
        GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_R3)) {
        angles.z = DegreesToRadians(0.0f);
    } else if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_L3)) {
        angles.z -= DegreesToRadians(0.25f);
    } else if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_R3)) {
        angles.z += DegreesToRadians(0.25f);
    }

    angles.x -= DegreesToRadians(2.0f * turnX);
    angles.y -= DegreesToRadians(2.0f * turnY);
    m_view.SetAngles(angles);
}

void CameraModeFree::OnSwitchOn(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        character->ReceiveCommand(new Player::IgnoreInputCommand(
            Player::IgnoreInputCommand::MODE_START, Player::IgnoreInputCommand::KIND_INPUT));
    }

    m_view.SetPoints(CameraManager::Instance()->GetView(0));
}

void CameraModeFree::OnSwitchOff(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        character->ReceiveCommand(new Player::IgnoreInputCommand(
            Player::IgnoreInputCommand::MODE_END, Player::IgnoreInputCommand::KIND_INPUT));
    }
}

CameraMode *CameraModeFree::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFree(params, unitIndex);
}

int CameraModeFree::GetId() {
    return Mode::Free;
}
