/* PJSCamera::CameraModeFixEye2 (described in Game/CameraModeFixEye2.h), USA (GUPE8P)
 * 0x801C0C9C-0x801C0FE0. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixEye2.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8040_vector_types.h"

using PJSCamera::CameraModeFixEye2;
using PJSCamera::UnkFixEye2Segment_801C0F90;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;

UnkFixEye2Segment_801C0F90::UnkFixEye2Segment_801C0F90()
    : field_0x0(lbl_8056EE28), field_0xC(lbl_8056EE28), field_0x18(0.0f) {}

Fn8040Vector3 UnkVector3_801C0F74::fn_801C0F74() const {
    return Fn8040Vector3(x, y, z);
}

Fn8040Vector3 UnkCameraModeParams_8000EBB0::fn_801C0F44() const {
    return field_0x34.fn_801C0F74();
}

/* Replaces the record at 0x0 with one built from the mode's copy of the parameter block and sets
 * the segment's ends to that block's vector at 0x0 and its vector at 0x34. */
CameraModeFixEye2::CameraModeFixEye2(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(new UnkFixEye2Segment_801C0F90) {
    m_points = fn_8000B3B4(m_params);
    field_0xAC->field_0x0 = fn_8000B398(&m_params);
    field_0xAC->field_0xC = m_params.fn_801C0F44();
}

CameraModeFixEye2::~CameraModeFixEye2() {}

/* Sets the start point to the point of the segment closest to the vector at 0x0 of the object
 * that fn_801C0B98 returns for the index at 0xA0, and the end point to that vector; passes that
 * object's vector at 0x30 to fn_8000ACE4 and stores the point's fraction along the segment,
 * clamped to [0, 1]. When the segment's squared length is below 0.0001, fn_8040FC78 sets the
 * fraction to 1 (USA 0x8040FCEC-0x8040FCF4) and returns the first end plus the whole segment, so
 * the start point is the second end (the one the constructor takes from the parameter block's
 * vector at 0x34) up to rounding, even when the first end is closer. */
void CameraModeFixEye2::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    PJSCamera::PJSCameraTargetInfo *target =
        fn_801C0B98(UnkManager_80009548::Instance(), field_0xA0);
    Line segment(field_0xAC->field_0x0, field_0xAC->field_0xC);
    float fraction;
    Fn8040Vector3 start;

    start = fn_8040FC78(&fraction, &segment, &target->field_0x0);
    if (fraction < 0.0f) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }

    fn_8000A5D4(&m_points, &start, &target->field_0x0);
    fn_8000ACE4(&m_points, target->field_0x30);
    field_0xAC->field_0x18 = fraction;
}

void CameraModeFixEye2::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeFixEye2::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixEye2::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeFixEye2(params, arg1);
}

int CameraModeFixEye2::UnkSlot0() {
    return 12;
}
