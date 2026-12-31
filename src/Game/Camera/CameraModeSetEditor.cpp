/* PJSCamera::CameraModeSetEditor (described in CameraModeSetEditor.h), USA (GUPE8P)
 * 0x801C5D50-0x801C6068. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeSetEditor.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include <cmath>

using PJSCamera::CameraModeSetEditor;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraScreenManager;

CameraModeSetEditor::CameraModeSetEditor(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_moveSpeed(10.0f), m_distance(100.0f) {
    m_angles.Clear();
}

CameraModeSetEditor::~CameraModeSetEditor() {}

/* By the first pad:
 * - The first stick moves the look point over the ground while Y and X are up, as seen from the
 *   camera of the screen (CameraScreenManager). Without that camera it moves along the axes.
 * - With X down the first stick moves the look point up and down.
 * - The second stick turns the camera, by the stick's values in degrees.
 * - With Y down the first stick changes the distance.
 * The eye then goes to its place by m_angles and m_distance. */
void CameraModeSetEditor::OnUpdate(float, CameraRequest *) {
    Vector3 look(m_view.GetLook());

    if (GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        GamePeripheralSingleton::Instance()->IsNotHeld(0, PadState::BUTTON_X)) {
        float moveX = GamePeripheralSingleton::Instance()->GetStickX(0);
        float moveZ = GamePeripheralSingleton::Instance()->GetStickY(0);
        Vector3 move(moveX, 0.0f, moveZ);
        RwCamera *camera = CameraScreenManager::Instance()->m_camera;

        if (camera) {
            RwFrame *frame = RwCameraGetFrame(camera);

            move = RotateY(move, std::atan2(frame->modelling.at.x, frame->modelling.at.z) -
                                     DegreesToRadians(180.0f));
        }

        look.z += move.z * m_moveSpeed;
        look.x += move.x * m_moveSpeed;
    }

    float turnY = GamePeripheralSingleton::Instance()->GetSubstickX(0);
    float turnX = GamePeripheralSingleton::Instance()->GetSubstickY(0);

    m_angles.y += DegreesToRadians(turnY);
    m_angles.x += DegreesToRadians(turnX);

    if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        m_distance += 2.0f * GamePeripheralSingleton::Instance()->GetStickY(0);
    }
    if (GamePeripheralSingleton::Instance()->IsHeld(0, PadState::BUTTON_X)) {
        look.y += -10.0f * GamePeripheralSingleton::Instance()->GetStickY(0);
    }

    Vector3 offset(0.0f, 0.0f, m_distance);

    offset = RotateX(offset, m_angles.x);
    offset = RotateY(offset, m_angles.y);
    m_view.SetPoints(offset + look, look);
}

void CameraModeSetEditor::OnSwitchOn(CameraRequest *) {}

void CameraModeSetEditor::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeSetEditor::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeSetEditor(params, unitIndex);
}

int CameraModeSetEditor::GetId() {
    return Mode::SetEditor;
}
