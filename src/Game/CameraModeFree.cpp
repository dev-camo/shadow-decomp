/* PJSCamera::CameraModeFree (described in Game/CameraModeFree.h), USA (GUPE8P)
 * 0x801C1884-0x801C1D98. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFree.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraMode.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerManage.h"
#include "Game/CameraManager.h"
#include "Game/UnkObject_80051734.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::CameraModeFree;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeFree::~CameraModeFree() {}

/* Moves and turns the mode's points with the first pad:
 * - X multiplies m_moveSpeed by 5, and sets it to 0.1 when the product is above 62.5;
 * - when the x or the y of the first stick is not 0, the x and z of the movement are m_moveSpeed *
 *   (c * x - s * y) and m_moveSpeed * (s * x + c * y), with c and s the cosine and sine of minus
 *   the y angle that GetAngles gives for the mode's points;
 * - with L the y of the movement is m_moveSpeed, otherwise, with R, minus m_moveSpeed; the movement
 *   is added to both points;
 * - turns the look point about the eye with SetAngles to the angles that GetAngles then gives,
 *   minus twice the y and the x of the second stick, as degrees, for x and y; z is set to 0 while
 *   L3 and R3 are both down, otherwise decreased (L3) or increased (R3) by 0.25 degrees, and kept
 *   when neither is. The GameCube's pad has no L3 and R3.
 * cos and sin are the double functions, as in the original (bl cos, bl sin and frsp at 0x801C1B3C
 * to 0x801C1B4C); cosf and sinf expand to the same calls but colour the registers differently
 * (measured). cosine and sine are declared before the test: declared inside its block, cosine and
 * the angle get each other's registers (measured). */
void CameraModeFree::OnUpdate(CameraRequest *, float) {
    float moveX = UnkObjectSingleton_80051734::Instance()->GetStickX(0);
    float moveZ = UnkObjectSingleton_80051734::Instance()->GetStickY(0);
    float turnY = UnkObjectSingleton_80051734::Instance()->GetSubstickX(0);
    float turnX = UnkObjectSingleton_80051734::Instance()->GetSubstickY(0);

    if (UnkObjectSingleton_80051734::Instance()->IsPressed(0, PadState::BUTTON_X)) {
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

        cosine = cos(angle);
        sine = sin(angle);

        move.x += m_moveSpeed * (cosine * moveX - sine * moveZ);
        move.z += m_moveSpeed * (sine * moveX + cosine * moveZ);
    }

    if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_L)) {
        move.y += m_moveSpeed;
    } else if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_R)) {
        move.y -= m_moveSpeed;
    }

    m_view.Move(move);

    Angle3 angles = m_view.GetAngles();

    if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_L3) &&
        UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_R3)) {
        angles.z = DegreesToRadians(0.0f);
    } else if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_L3)) {
        angles.z -= DegreesToRadians(0.25f);
    } else if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_R3)) {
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
        character->ReceiveCommand(new Player::IgnoreInputCommand(2, 0));
    }

    m_view.SetPoints(CameraManager::Instance()->GetView(0));
}

void CameraModeFree::OnSwitchOff(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        character->ReceiveCommand(new Player::IgnoreInputCommand(3, 0));
    }
}

CameraMode *CameraModeFree::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeFree(params, unitIndex);
}

int CameraModeFree::GetId() {
    return Mode::Free;
}
