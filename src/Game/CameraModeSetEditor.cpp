/* PJSCamera::CameraModeSetEditor (described in Game/CameraModeSetEditor.h), USA (GUPE8P)
 * 0x801C5D50-0x801C6068. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeSetEditor.h"
#include "Game/AngleConversion.h"
#include "Game/PJSCameraMode.h"
#include "Game/UnkObject_80051734.h"
#include "Game/CameraScreenManager.h"
#include "Game/Geometry.h"
#include "rw/rwcore.h"
#include <cmath>

using PJSCamera::CameraModeSetEditor;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraScreenManager;

CameraModeSetEditor::CameraModeSetEditor(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), field_0xB8(10.0f), field_0xBC(100.0f) {
    field_0xAC.Clear();
}

CameraModeSetEditor::~CameraModeSetEditor() {}

/* Moves the look point and places the eye by the first pad:
 * - when Y and X are both up, adds the vector (x, 0, y) of the first stick times field_0xB8 to the
 *   look point's x and z; when CameraScreenManager's camera is not null, the vector is first
 *   rotated about the y axis by the angle that std::atan2 gives for the x and z of the at vector of
 *   the camera's frame, minus 180 degrees;
 * - adds the x and the y of the second stick, as degrees, to the y and x of field_0xAC;
 * - when Y is down, adds twice the y of the first stick to field_0xBC, and when X is down, adds -10
 *   times that y to the look point's y.
 * It then stores the look point in the mode, and as the eye the look point plus (0, 0, field_0xBC)
 * rotated about the x axis by field_0xAC.x and about the y axis by field_0xAC.y. The look point's z
 * is updated before its x, as in the original (stores at 0x801C5E88 and 0x801C5E8C). */
void CameraModeSetEditor::OnUpdate(CameraRequest *, float) {
    Vector3 look(m_view.m_look);

    if (UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_X)) {
        float moveX = UnkObjectSingleton_80051734::Instance()->GetStickX(0);
        float moveZ = UnkObjectSingleton_80051734::Instance()->GetStickY(0);
        Vector3 move(moveX, 0.0f, moveZ);
        RwCamera *camera = CameraScreenManager::Instance()->m_camera;

        if (camera != NULL) {
            RwFrame *frame = RwCameraGetFrame(camera);

            move = RotateY(move, std::atan2(frame->modelling.at.x, frame->modelling.at.z) -
                                     DegreesToRadians(180.0f));
        }

        look.z += move.z * field_0xB8;
        look.x += move.x * field_0xB8;
    }

    float turnY = UnkObjectSingleton_80051734::Instance()->GetSubstickX(0);
    float turnX = UnkObjectSingleton_80051734::Instance()->GetSubstickY(0);

    field_0xAC.y += DegreesToRadians(turnY);
    field_0xAC.x += DegreesToRadians(turnX);

    if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        field_0xBC += 2.0f * UnkObjectSingleton_80051734::Instance()->GetStickY(0);
    }
    if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_X)) {
        look.y += -10.0f * UnkObjectSingleton_80051734::Instance()->GetStickY(0);
    }

    Vector3 offset(0.0f, 0.0f, field_0xBC);

    offset = RotateX(offset, field_0xAC.x);
    offset = RotateY(offset, field_0xAC.y);

    const Vector3 &eye = offset + look;

    m_view.SetPoints(eye, look);
}

void CameraModeSetEditor::OnSwitchOn(CameraRequest *) {}

void CameraModeSetEditor::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeSetEditor::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeSetEditor(params, unitIndex);
}

int CameraModeSetEditor::GetId() {
    return Mode::SetEditor;
}
