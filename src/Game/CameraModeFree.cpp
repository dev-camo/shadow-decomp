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
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;

CameraModeFree::~CameraModeFree() {}

/* Moves and turns the mode's points, with "element" for m_states[0] of fn_80051734's object:
 * - when bit 0x8 of element.pressed is set, multiplies m_moveSpeed by 5, and sets it to 0.1 when
 *   the product is above 62.5;
 * - when element.stick.x (x) or element.stick.y (z) is not 0, the x and z of the movement are
 *   m_moveSpeed * (c * x - s * z) and m_moveSpeed * (s * x + c * z), with c and s the cosine and
 *   sine of minus the y angle that GetAngles gives for the mode's points;
 * - when bit 0x1000 of element.held is set the y of the movement is m_moveSpeed, otherwise, when
 *   its bit 0x2000 is set, minus m_moveSpeed; the movement is added to both points;
 * - turns the end point about the start point with SetAngles to the angles that GetAngles then
 *   gives, minus twice element.substick.y and element.substick.x, as degrees, for x and y; z is
 *   set to 0 when bits 0x10000 and 0x20000 of element.held are both set, otherwise decreased (bit
 *   0x10000) or increased (bit 0x20000) by 0.25 degrees, and kept when neither is set.
 * cos and sin are the double functions, as in the original (bl cos, bl sin and frsp at 0x801C1B3C
 * to 0x801C1B4C); cosf and sinf expand to the same calls but colour the registers differently
 * (measured). cosine and sine are declared before the test: declared inside its block, cosine and
 * the angle get each other's registers (measured). */
void CameraModeFree::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    float moveX = UnkObjectSingleton_80051734::Instance()->m_states[0].stick.x;
    float moveZ = UnkObjectSingleton_80051734::Instance()->m_states[0].stick.y;
    float turnY = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.x;
    float turnX = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.y;

    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].pressed & 0x8) == 0x8) {
        m_moveSpeed *= 5.0f;
        if (m_moveSpeed > 62.5f) {
            m_moveSpeed = 0.1f;
        }
    }

    float yaw = m_points.GetAngles().y;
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

    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x1000) == 0x1000) {
        move.y += m_moveSpeed;
    } else if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x2000) == 0x2000) {
        move.y -= m_moveSpeed;
    }

    m_points.Move(move);

    Angle3 angles = m_points.GetAngles();

    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x10000) == 0x10000 &&
        (UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x20000) == 0x20000) {
        angles.z = DegreesToRadians(0.0f);
    } else if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x10000) == 0x10000) {
        angles.z -= DegreesToRadians(0.25f);
    } else if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x20000) == 0x20000) {
        angles.z += DegreesToRadians(0.25f);
    }

    angles.x -= DegreesToRadians(2.0f * turnX);
    angles.y -= DegreesToRadians(2.0f * turnY);
    m_points.SetAngles(angles);
}

void CameraModeFree::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        character->ReceiveCommand(new Player::IgnoreInputCommand(2, 0));
    }

    m_points.SetPoints(CameraManager::Instance()->GetView(0));
}

void CameraModeFree::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        character->ReceiveCommand(new Player::IgnoreInputCommand(3, 0));
    }
}

CameraMode *CameraModeFree::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFree(params, arg1);
}

int CameraModeFree::UnkSlot0() {
    return 1;
}
