/* PJSCamera::CameraModeSetCamEdit (described in CameraModeSetCamEdit.h), USA (GUPE8P)
 * 0x801C55D4-0x801C5D50. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeSetCamEdit.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Math/Geometry.h"
#include <cmath>

using PJSCamera::CameraModeSetCamEdit;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeSetCamEdit::CameraModeSetCamEdit(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_moveSpeed(2.5f), m_distance(100.0f), m_canMoveLook(1),
      m_canMoveEye(1), m_canTurn(1), m_canChangeDistance(1), m_moveTogether(1) {
    m_angles.Clear();
}

CameraModeSetCamEdit::~CameraModeSetCamEdit() {}

void CameraModeSetCamEdit::OnUpdate(float, CameraRequest *) {
    if (m_moveTogether != 0) {
        MoveCamera();
    } else {
        MoveEyeOrLook();
    }
}

void CameraModeSetCamEdit::OnSwitchOn(CameraRequest *) {}

void CameraModeSetCamEdit::OnSwitchOff(CameraRequest *) {}

/* By the first pad:
 * - The first stick moves the look point over the ground, as seen from the camera.
 * - With X down the first stick moves the look point up and down.
 * - The second stick turns the camera, by the stick's values in degrees.
 * - With Y down the first stick changes the distance.
 * The first and the third need Y, X and R2 to be up.
 *
 * The eye then goes to its place by m_angles and m_distance. Without m_canMoveEye it stays, and
 * m_angles and m_distance are measured from the two points. */
void CameraModeSetCamEdit::MoveCamera() {
    Vector3 look(m_view.GetLook());

    if (m_canMoveLook != 0 &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
        float moveX = GamePeripheralSingleton::Instance()->GetStickX(0);
        float moveZ = GamePeripheralSingleton::Instance()->GetStickY(0);
        Vector3 move(moveX, 0.0f, moveZ);
        Vector3 view = m_view.GetDirection();

        const float halfTurn = 180.0f * (g_pi / 180.0f);
        float angle = std::atan2(view.x, view.z);
        move = RotateY(move, angle - halfTurn);
        look.z += move.z * m_moveSpeed;
        look.x += move.x * m_moveSpeed;
    }

    if (m_canMoveEye != 0 && m_canTurn != 0 &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
        float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
        float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);

        m_angles.y += DegreesToRadians(turnY);
        m_angles.x += DegreesToRadians(turnX);
    }

    if (m_canMoveEye != 0 && m_canChangeDistance != 0 &&
        GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        m_distance += 0.4f * (m_moveSpeed * GamePeripheralSingleton::Instance()->GetStickY(0));
    }

    if (m_canMoveLook != 0 && GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_X)) {
        look.y += -m_moveSpeed * GamePeripheralSingleton::Instance()->GetStickY(0);
    }

    if (m_canMoveEye != 0) {
        Vector3 offset(0.0f, 0.0f, m_distance);

        offset = RotateX(offset, m_angles.x);
        offset = RotateY(offset, m_angles.y);
        m_view.SetPoints(offset + look, look);
    } else {
        Vector3 offset = m_view.m_eye - look;

        m_distance = offset.Length();
        offset.Normalize();
        GetAngleXY(offset, &m_angles.x, &m_angles.y);
        m_view.SetLook(look);
    }
}

/* While the second stick is more than 0.25 off its center or Y is down, the eye moves around the
 * look point: the second stick turns it while Y, X and R2 are up, and with Y down the first stick
 * changes the distance. Otherwise the look point moves as in MoveCamera, the eye stays, and
 * m_angles and m_distance are measured from the two points.
 *
 * Matching workaround: both updates name the half turn and use the same calculation as
 * DegreesToRadians. Calling the helper here puts the result in f30 instead of f28 across std::atan2
 * (0x801C5848), even with a named result. Revisit if the original angle conversion is recovered. */
void CameraModeSetCamEdit::MoveEyeOrLook() {
    Vector3 look(m_view.GetLook());
    int moveEye = 0;
    float moveX = GamePeripheralSingleton::Instance()->GetStickX(0);
    float moveZ = GamePeripheralSingleton::Instance()->GetStickY(0);
    float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
    float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);
    Vector2 turn(turnY, turnX);

    if (turn.Length() > 0.25f ||
        GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        moveEye = 1;
    }

    if (moveEye) {
        if (GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
            GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
            GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
            m_angles.y += DegreesToRadians(turnY);
            m_angles.x += DegreesToRadians(turnX);
        }

        if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
            m_distance += 0.4f * (moveZ * m_moveSpeed);
        }

        Vector3 offset(0.0f, 0.0f, m_distance);

        offset = RotateX(offset, m_angles.x);
        offset = RotateY(offset, m_angles.y);
        m_view.SetPoints(offset + look, look);
    } else {
        if (GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
            GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
            GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
            Vector3 move(moveX, 0.0f, moveZ);
            Vector3 view = m_view.GetDirection();

            const float halfTurn = 180.0f * (g_pi / 180.0f);
            float angle = std::atan2(view.x, view.z);
            move = RotateY(move, angle - halfTurn);
            look.z += move.z * m_moveSpeed;
            look.x += move.x * m_moveSpeed;
        }

        if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_X)) {
            look.y += moveZ * -m_moveSpeed;
        }

        Vector3 offset = m_view.m_eye - look;

        m_distance = offset.Length();
        offset.Normalize();
        GetAngleXY(offset, &m_angles.x, &m_angles.y);
        m_view.SetLook(look);
    }
}

CameraMode *CameraModeSetCamEdit::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeSetCamEdit(params, unitIndex);
}

int CameraModeSetCamEdit::GetId() {
    return Mode::SetCamEdit;
}
