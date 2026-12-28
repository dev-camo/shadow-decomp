/* PJSCamera::CameraModeSetCamEdit (described in Game/CameraModeSetCamEdit.h), USA (GUPE8P)
 * 0x801C55D4-0x801C5D50. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeSetCamEdit.h"
#include "Game/AngleConversion.h"
#include "Game/PJSCameraMode.h"
#include "Game/UnkObject_80051734.h"
#include "Game/Geometry.h"
#include <cmath>

using PJSCamera::CameraModeSetCamEdit;
using Sonicteam::System::Peripheral::PadState;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeSetCamEdit::CameraModeSetCamEdit(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), field_0xB8(2.5f), field_0xBC(100.0f), field_0xC0(1),
      field_0xC4(1), field_0xC8(1), field_0xCC(1), field_0xD0(1) {
    field_0xAC.Clear();
}

CameraModeSetCamEdit::~CameraModeSetCamEdit() {}

void CameraModeSetCamEdit::OnUpdate(CameraRequest *, float) {
    if (field_0xD0 != 0) {
        fn_801C593C();
    } else {
        fn_801C562C();
    }
}

void CameraModeSetCamEdit::OnSwitchOn(CameraRequest *) {}

void CameraModeSetCamEdit::OnSwitchOff(CameraRequest *) {}

/* The update with the flags, by the first pad:
 * - when field_0xC0 is not 0 and Y, X and R2 are all up, rotates (x, 0, y) of the first stick about
 *   the y axis by the angle that std::atan2 gives for the x and z of the look point minus the eye,
 *   minus 180 degrees, and adds its x and z times field_0xB8 to the look point's;
 * - when field_0xC4 and field_0xC8 are not 0 and the three buttons are up, adds the x and the y of
 *   the second stick, as degrees, to the y and x of field_0xAC;
 * - when field_0xC4 and field_0xCC are not 0 and Y is down, adds 0.4 * field_0xB8 times the y of
 *   the first stick to field_0xBC;
 * - when field_0xC0 is not 0 and X is down, adds -field_0xB8 times the y of the first stick to the
 *   look point's y.
 * When field_0xC4 is not 0 it then stores the look point in the mode, and as the eye the look point
 * plus (0, 0, field_0xBC) rotated about the x axis by field_0xAC.x and about the y axis by
 * field_0xAC.y. Otherwise it stores the distance from the look point to the eye in field_0xBC and
 * the pitch and yaw of that direction, normalised by Vector3::Normalize (GetAngleXY), in
 * field_0xAC.x and field_0xAC.y, and stores only the moved look point in the mode. */
void CameraModeSetCamEdit::fn_801C593C() {
    Vector3 look(m_view.m_look);

    if (field_0xC0 != 0 &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
        float moveX = UnkObjectSingleton_80051734::Instance()->GetStickX(0);
        float moveZ = UnkObjectSingleton_80051734::Instance()->GetStickY(0);
        Vector3 move(moveX, 0.0f, moveZ);
        Vector3 view = m_view.GetDirection();

        const float halfTurn = 180.0f * (g_pi / 180.0f);
        move = RotateY(move, std::atan2(view.x, view.z) - halfTurn);
        look.z += move.z * field_0xB8;
        look.x += move.x * field_0xB8;
    }

    if (field_0xC4 != 0 && field_0xC8 != 0 &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
        UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
        float turnY = UnkObjectSingleton_80051734::Instance()->GetSubstickX(0);
        float turnX = UnkObjectSingleton_80051734::Instance()->GetSubstickY(0);

        field_0xAC.y += DegreesToRadians(turnY);
        field_0xAC.x += DegreesToRadians(turnX);
    }

    if (field_0xC4 != 0 && field_0xCC != 0 &&
        UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        field_0xBC += 0.4f * (field_0xB8 * UnkObjectSingleton_80051734::Instance()->GetStickY(0));
    }

    if (field_0xC0 != 0 && UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_X)) {
        look.y += -field_0xB8 * UnkObjectSingleton_80051734::Instance()->GetStickY(0);
    }

    if (field_0xC4 != 0) {
        Vector3 offset(0.0f, 0.0f, field_0xBC);

        offset = RotateX(offset, field_0xAC.x);
        offset = RotateY(offset, field_0xAC.y);

        const Vector3 &eye = offset + look;

        m_view.SetPoints(eye, look);
    } else {
        Vector3 direction = m_view.m_eye - look;

        field_0xBC = direction.Length();
        direction.Normalize();
        GetAngleXY(direction, &field_0xAC.x, &field_0xAC.y);
        m_view.SetLook(look);
    }
}

/* The update without the flags, by the first pad. While the second stick is more than 0.25 off its
 * center (a NaN length is not) or Y is down, it turns the eye around the look point: it adds the x
 * and the y of that stick, as degrees, to the y and x of field_0xAC when Y, X and R2 are all up,
 * adds 0.4 * field_0xB8 times the y of the first stick to field_0xBC when Y is down, and places the
 * eye as fn_801C593C does. Otherwise it moves the look point as fn_801C593C does (with the three
 * buttons up, then with X down for the y) and takes field_0xBC and field_0xAC from the points. The
 * sticks are read once at the start.
 * Matching workaround: both updates name the half turn and use the same calculation as
 * DegreesToRadians. Calling the helper here puts the result in f30 instead of f28 across std::atan2
 * (0x801C5848), even with a named result. Revisit if the original angle conversion is recovered. */
void CameraModeSetCamEdit::fn_801C562C() {
    Vector3 look(m_view.m_look);
    int orbit = 0;
    float moveX = UnkObjectSingleton_80051734::Instance()->GetStickX(0);
    float moveZ = UnkObjectSingleton_80051734::Instance()->GetStickY(0);
    float turnY = UnkObjectSingleton_80051734::Instance()->GetSubstickX(0);
    float turnX = UnkObjectSingleton_80051734::Instance()->GetSubstickY(0);
    Vector2 turn(turnY, turnX);

    if (turn.Length() > 0.25f ||
        UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
        orbit = 1;
    }

    if (orbit) {
        if (UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
            UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
            UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
            field_0xAC.y += DegreesToRadians(turnY);
            field_0xAC.x += DegreesToRadians(turnX);
        }

        if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_Y)) {
            field_0xBC += 0.4f * (moveZ * field_0xB8);
        }

        Vector3 offset(0.0f, 0.0f, field_0xBC);

        offset = RotateX(offset, field_0xAC.x);
        offset = RotateY(offset, field_0xAC.y);

        const Vector3 &eye = offset + look;

        m_view.SetPoints(eye, look);
    } else {
        if (UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_Y) &&
            UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_X) &&
            UnkObjectSingleton_80051734::Instance()->IsNotHeld(0, PadState::BUTTON_R2)) {
            Vector3 move(moveX, 0.0f, moveZ);
            Vector3 view = m_view.GetDirection();

            const float halfTurn = 180.0f * (g_pi / 180.0f);
            move = RotateY(move, std::atan2(view.x, view.z) - halfTurn);
            look.z += move.z * field_0xB8;
            look.x += move.x * field_0xB8;
        }

        if (UnkObjectSingleton_80051734::Instance()->IsHeld(0, PadState::BUTTON_X)) {
            look.y += moveZ * -field_0xB8;
        }

        Vector3 direction = m_view.m_eye - look;

        field_0xBC = direction.Length();
        direction.Normalize();
        GetAngleXY(direction, &field_0xAC.x, &field_0xAC.y);
        m_view.SetLook(look);
    }
}

CameraMode *CameraModeSetCamEdit::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeSetCamEdit(params, unitIndex);
}

int CameraModeSetCamEdit::GetId() {
    return Mode::SetCamEdit;
}
