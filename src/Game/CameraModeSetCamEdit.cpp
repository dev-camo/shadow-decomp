/* PJSCamera::CameraModeSetCamEdit (described in Game/CameraModeSetCamEdit.h), USA (GUPE8P)
 * 0x801C55D4-0x801C5D50. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeSetCamEdit.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040_vector_types.h"

using PJSCamera::CameraModeSetCamEdit;
using SonicteamUSA::System::Camera::CameraMode;

CameraModeSetCamEdit::CameraModeSetCamEdit(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(0.0f, 0.0f, 0.0f), field_0xB8(2.5f),
      field_0xBC(100.0f), field_0xC0(1), field_0xC4(1), field_0xC8(1), field_0xCC(1),
      field_0xD0(1) {
    fn_8040E970(&field_0xAC);
}

CameraModeSetCamEdit::~CameraModeSetCamEdit() {}

void CameraModeSetCamEdit::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    if (field_0xD0 != 0) {
        fn_801C593C();
    } else {
        fn_801C562C();
    }
}

void CameraModeSetCamEdit::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeSetCamEdit::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

/* The update with the flags, with "element" for the first element of fn_80051734's object and "the
 * three bits" for bits 0x10, 0x8 and 0x8000 of the element's word at 0x4, all set:
 * - when field_0xC0 is not 0 and the three bits are set, rotates (element.field_0x10.x, 0,
 *   element.field_0x10.y) about the y axis by the angle that fn_80016260 gives for the x and z of the
 *   end point minus the start point, minus 180 degrees, and adds its x and z times field_0xB8 to
 *   the end point's;
 * - when field_0xC4 and field_0xC8 are not 0 and the three bits are set, adds element.field_0x1C.x
 *   and element.field_0x1C.y, as degrees, to the y and x of field_0xAC;
 * - when field_0xC4 and field_0xCC are not 0 and bit 0x10 of the element's first word is set, adds
 *   0.4 * field_0xB8 * element.field_0x10.y to field_0xBC;
 * - when field_0xC0 is not 0 and bit 0x8 of the element's first word is set, adds -field_0xB8 *
 *   element.field_0x10.y to the end point's y.
 * When field_0xC4 is not 0 it then passes to fn_8000A5D4 the end point plus (0, 0, field_0xBC)
 * rotated about the x axis by field_0xAC.x and about the y axis by field_0xAC.y as the start point,
 * and the end point. Otherwise it stores the distance from the end point to the start point in
 * field_0xBC and the pitch and yaw of that direction, normalised by fn_8040CE74 (fn_8003B9E8), in
 * field_0xAC.x and field_0xAC.y, and passes the start point and the moved end point to fn_8000A5D4.
 * Matching workaround: in the third and fourth tests' bodies element.field_0x10.y is read through a
 * local reference to the element: read straight from fn_80051734's result it is loaded before
 * field_0xB8, while the original loads field_0xB8 first (0x801C5B00, 0x801C5B40; measured). How the
 * original source held the value is not known. Revisit when the original form of these reads is
 * found. */
void CameraModeSetCamEdit::fn_801C593C() {
    Fn8040Vector3 end(m_points.m_end);

    if (field_0xC0 != 0 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x10) == 0x10 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8) == 0x8 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8000) == 0x8000) {
        float moveX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.x;
        float moveZ = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.y;
        Fn8040Vector3 move(moveX, 0.0f, moveZ);
        Fn8040Vector3 view = fn_8000A3BC(&m_points);

        const float halfTurn = 180.0f * (lbl_805FAD38 / 180.0f);
        move = fn_8040D0AC(move, fn_80016260(view.x, view.z) - halfTurn);
        end.z += move.z * field_0xB8;
        end.x += move.x * field_0xB8;
    }

    if (field_0xC4 != 0 && field_0xC8 != 0 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x10) == 0x10 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8) == 0x8 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8000) == 0x8000) {
        float turnY = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.x;
        float turnX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.y;

        field_0xAC.y += DegreesToRadians(turnY);
        field_0xAC.x += DegreesToRadians(turnX);
    }

    if (field_0xC4 != 0 && field_0xCC != 0 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x10) == 0x10) {
        const Fn8040DD24State &element = UnkObjectSingleton_80051734::Instance()->field_0x28[0];

        field_0xBC += 0.4f * (field_0xB8 * element.field_0x10.y);
    }

    if (field_0xC0 != 0 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x8) == 0x8) {
        const Fn8040DD24State &element = UnkObjectSingleton_80051734::Instance()->field_0x28[0];

        end.y += -field_0xB8 * element.field_0x10.y;
    }

    if (field_0xC4 != 0) {
        Fn8040Vector3 offset(0.0f, 0.0f, field_0xBC);

        offset = fn_8040D118(offset, field_0xAC.x);
        offset = fn_8040D0AC(offset, field_0xAC.y);

        const Fn8040Vector3 &start = offset + end;

        fn_8000A5D4(&m_points, &start, &end);
    } else {
        Fn8040Vector3 direction = m_points.m_start - end;

        field_0xBC = fn_8040CF50(direction);
        fn_8040CE74(&direction);
        fn_8003B9E8(direction, &field_0xAC.x, &field_0xAC.y);
        fn_8000A5D4(&m_points, &m_points.m_start, &end);
    }
}

/* The update without the flags, with "element" for the first element of fn_80051734's object. When
 * the length of (element.field_0x1C.x, element.field_0x1C.y) is above 0.25 (a NaN length is not) or bit
 * 0x10 of the element's first word is set, it turns the start point around the end point: it adds
 * the two floats, as degrees, to the y and x of field_0xAC when bits 0x10, 0x8 and 0x8000 of the
 * element's word at 0x4 are all set, adds 0.4 * element.field_0x10.y * field_0xB8 to field_0xBC when
 * bit 0x10 of the first word is set, and places the start point as fn_801C593C does. Otherwise it
 * moves the end point as fn_801C593C does (the bits at 0x4, then bit 0x8 of the first word for the
 * y) and takes field_0xBC and field_0xAC from the points.
 * The four floats are read once at the start.
 * Matching workaround: both updates name the half turn and use the same calculation as
 * DegreesToRadians. Calling the helper here puts the result in f30 instead of f28 across
 * fn_80016260 (0x801C5848), even with a named result. Revisit if the original angle conversion
 * is recovered. */
void CameraModeSetCamEdit::fn_801C562C() {
    Fn8040Vector3 end(m_points.m_end);
    int orbit = 0;
    float moveX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.x;
    float moveZ = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.y;
    float turnY = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.x;
    float turnX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.y;
    Fn8040Vector2 turn(turnY, turnX);

    if (fn_8040CCEC(&turn) > 0.25f ||
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x10) == 0x10) {
        orbit = 1;
    }

    if (orbit) {
        if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x10) == 0x10 &&
            (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8) == 0x8 &&
            (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8000) == 0x8000) {
            field_0xAC.y += DegreesToRadians(turnY);
            field_0xAC.x += DegreesToRadians(turnX);
        }

        if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x10) == 0x10) {
            field_0xBC += 0.4f * (moveZ * field_0xB8);
        }

        Fn8040Vector3 offset(0.0f, 0.0f, field_0xBC);

        offset = fn_8040D118(offset, field_0xAC.x);
        offset = fn_8040D0AC(offset, field_0xAC.y);

        const Fn8040Vector3 &start = offset + end;

        fn_8000A5D4(&m_points, &start, &end);
    } else {
        if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x10) == 0x10 &&
            (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8) == 0x8 &&
            (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8000) == 0x8000) {
            Fn8040Vector3 move(moveX, 0.0f, moveZ);
            Fn8040Vector3 view = fn_8000A3BC(&m_points);

            const float halfTurn = 180.0f * (lbl_805FAD38 / 180.0f);
            move = fn_8040D0AC(move, fn_80016260(view.x, view.z) - halfTurn);
            end.z += move.z * field_0xB8;
            end.x += move.x * field_0xB8;
        }

        if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x8) == 0x8) {
            end.y += moveZ * -field_0xB8;
        }

        Fn8040Vector3 direction = m_points.m_start - end;

        field_0xBC = fn_8040CF50(direction);
        fn_8040CE74(&direction);
        fn_8003B9E8(direction, &field_0xAC.x, &field_0xAC.y);
        fn_8000A5D4(&m_points, &m_points.m_start, &end);
    }
}

CameraMode *CameraModeSetCamEdit::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeSetCamEdit(params, arg1);
}

int CameraModeSetCamEdit::UnkSlot0() {
    return 6;
}
