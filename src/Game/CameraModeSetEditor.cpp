/* PJSCamera::CameraModeSetEditor (described in Game/CameraModeSetEditor.h), USA (GUPE8P)
 * 0x801C5D50-0x801C6068. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeSetEditor.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rwcore.h"

using PJSCamera::CameraModeSetEditor;
using SonicteamUSA::System::Camera::CameraMode;

CameraModeSetEditor::CameraModeSetEditor(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(0.0f, 0.0f, 0.0f), field_0xB8(10.0f),
      field_0xBC(100.0f) {
    fn_8040E970(&field_0xAC);
}

CameraModeSetEditor::~CameraModeSetEditor() {}

/* Moves the end point and places the start point, with "element" for the first element of
 * fn_80051734's object:
 * - when bits 0x10 and 0x8 of the element's word at 0x4 are both set, adds the vector (field_0x10,
 *   0, field_0x14) times field_0xB8 to the end point's x and z; when UnkSingleton_8000DCC0's camera
 *   is not null, the vector is first rotated about the y axis by the angle that fn_80016260 gives
 *   for the x and z of the at vector of the camera's frame, minus 180 degrees;
 * - adds field_0x1C and field_0x20, as degrees, to the y and x of field_0xAC;
 * - when bit 0x10 of the element's first word is set, adds twice field_0x14 to field_0xBC, and
 *   when its bit 0x8 is set, adds -10 times field_0x14 to the end point's y.
 * It then passes to fn_8000A5D4 the end point plus (0, 0, field_0xBC) rotated about the x axis by
 * field_0xAC.x and about the y axis by field_0xAC.y as the start point, and the end point.
 * The end point's z is updated before its x, as in the original (stores at 0x801C5E88 and
 * 0x801C5E8C).
 * Matching workaround: after the last two bit tests field_0x14 is read through a local
 * reference to the element. Read straight from fn_80051734's result, as the first test's body
 * reads field_0x10 and field_0x14, it is loaded before the constant that multiplies it, while
 * the original loads the constant first (0x801C5EE4, 0x801C5F10); a local pointer to the object
 * gives the original's order too (measured). How the original source held the value is not
 * known. Revisit when the original form of these reads is found. */
void CameraModeSetEditor::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    Fn8040Vector3 end(m_points.m_end);

    if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x10) == 0x10 &&
        (UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x4 & 0x8) == 0x8) {
        float moveX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.x;
        float moveZ = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x10.y;
        Fn8040Vector3 move(moveX, 0.0f, moveZ);
        RwCamera *camera = UnkSingleton_8000DCC0::Instance()->field_0x0;

        if (camera != NULL) {
            RwFrame *frame = static_cast<RwFrame *>(camera->object.parent);

            move = fn_8040D0AC(move, fn_80016260(frame->modelling.at.x, frame->modelling.at.z) -
                                         DegreesToRadians(180.0f));
        }

        end.z += move.z * field_0xB8;
        end.x += move.x * field_0xB8;
    }

    float turnY = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.x;
    float turnX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.y;

    field_0xAC.y += DegreesToRadians(turnY);
    field_0xAC.x += DegreesToRadians(turnX);

    if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x10) == 0x10) {
        const Fn8040DD24State &element = UnkObjectSingleton_80051734::Instance()->field_0x28[0];

        field_0xBC += 2.0f * element.field_0x10.y;
    }
    if ((UnkObjectSingleton_80051734::Instance()->field_0x28[0].flags & 0x8) == 0x8) {
        const Fn8040DD24State &element = UnkObjectSingleton_80051734::Instance()->field_0x28[0];

        end.y += -10.0f * element.field_0x10.y;
    }

    Fn8040Vector3 offset(0.0f, 0.0f, field_0xBC);

    offset = fn_8040D118(offset, field_0xAC.x);
    offset = fn_8040D0AC(offset, field_0xAC.y);

    const Fn8040Vector3 &start = offset + end;

    fn_8000A5D4(&m_points, &start, &end);
}

void CameraModeSetEditor::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeSetEditor::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeSetEditor::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeSetEditor(params, arg1);
}

int CameraModeSetEditor::UnkSlot0() {
    return 5;
}
