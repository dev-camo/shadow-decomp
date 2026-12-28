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
using SonicteamUSA::System::Camera::CameraScreenManager;

CameraModeSetEditor::CameraModeSetEditor(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xB8(10.0f), field_0xBC(100.0f) {
    field_0xAC.Clear();
}

CameraModeSetEditor::~CameraModeSetEditor() {}

/* Moves the end point and places the start point, with "element" for m_states[0] of fn_80051734's
 * object:
 * - when bits 0x10 and 0x8 of element.notHeld are both set, adds the vector (stick.x, 0, stick.y)
 *   times field_0xB8 to the end point's x and z; when CameraScreenManager's camera is not null, the
 *   vector is first rotated about the y axis by the angle that std::atan2 gives for the x and z of
 *   the at vector of the camera's frame, minus 180 degrees;
 * - adds substick.x and substick.y, as degrees, to the y and x of field_0xAC;
 * - when bit 0x10 of element.held is set, adds twice stick.y to field_0xBC, and when its bit 0x8 is
 *   set, adds -10 times stick.y to the end point's y.
 * It then stores the end point in the mode, and as the start point the end point plus (0, 0,
 * field_0xBC) rotated about the x axis by field_0xAC.x and about the y axis by field_0xAC.y. The
 * end point's z is updated before its x, as in the original (stores at 0x801C5E88 and 0x801C5E8C).
 * Matching workaround: after the last two bit tests stick.y is read through a local reference to
 * the element. Read straight from fn_80051734's result, as the first test's body reads stick.x and
 * stick.y, it is loaded before the constant that multiplies it, while the original loads the
 * constant first (0x801C5EE4, 0x801C5F10); a local pointer to the object gives the original's order
 * too (measured). How the original source held the value is not known. Revisit when the original
 * form of these reads is found. */
void CameraModeSetEditor::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    Vector3 end(m_points.m_end);

    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].notHeld & 0x10) == 0x10 &&
        (UnkObjectSingleton_80051734::Instance()->m_states[0].notHeld & 0x8) == 0x8) {
        float moveX = UnkObjectSingleton_80051734::Instance()->m_states[0].stick.x;
        float moveZ = UnkObjectSingleton_80051734::Instance()->m_states[0].stick.y;
        Vector3 move(moveX, 0.0f, moveZ);
        RwCamera *camera = CameraScreenManager::Instance()->field_0x0;

        if (camera != NULL) {
            RwFrame *frame = RwCameraGetFrame(camera);

            move = RotateY(move, std::atan2(frame->modelling.at.x, frame->modelling.at.z) -
                                     DegreesToRadians(180.0f));
        }

        end.z += move.z * field_0xB8;
        end.x += move.x * field_0xB8;
    }

    float turnY = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.x;
    float turnX = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.y;

    field_0xAC.y += DegreesToRadians(turnY);
    field_0xAC.x += DegreesToRadians(turnX);

    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x10) == 0x10) {
        const PadState &element = UnkObjectSingleton_80051734::Instance()->m_states[0];

        field_0xBC += 2.0f * element.stick.y;
    }
    if ((UnkObjectSingleton_80051734::Instance()->m_states[0].held & 0x8) == 0x8) {
        const PadState &element = UnkObjectSingleton_80051734::Instance()->m_states[0];

        end.y += -10.0f * element.stick.y;
    }

    Vector3 offset(0.0f, 0.0f, field_0xBC);

    offset = RotateX(offset, field_0xAC.x);
    offset = RotateY(offset, field_0xAC.y);

    const Vector3 &start = offset + end;

    m_points.SetPoints(start, end);
}

void CameraModeSetEditor::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeSetEditor::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeSetEditor::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeSetEditor(params, arg1);
}

int CameraModeSetEditor::UnkSlot0() {
    return 5;
}
