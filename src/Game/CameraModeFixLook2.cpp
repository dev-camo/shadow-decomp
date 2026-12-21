/* PJSCamera::CameraModeFixLook2 (described in Game/CameraModeFixLook2.h), USA (GUPE8P)
 * 0x801C1328-0x801C1884. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLook2.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"

using PJSCamera::CameraModeFixLook2;
using PJSCamera::UnkFixLook2State_801C1804;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;

/* The defaults of the state's two pairs of floats (names inferred: UnkSlot1 uses the first pair
 * as the distance of the start point from the target point and the second as the target point's
 * height along the target's vector at 0x30).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises these floats at startup. The original's static initialiser (0x801C1870) stores both
 * to .sbss; a constant initialiser would give initialised data and no stores. Revisit when the
 * original initialiser expression is found. */
static const float s_defaultDistance = UnkStartupFloat_800E2570(60.0f).value;
static const float s_defaultHeight = UnkStartupFloat_800E2570(10.0f).value;

UnkFixLook2State_801C1804::UnkFixLook2State_801C1804()
    : field_0x0(s_defaultDistance), field_0x4(s_defaultHeight), field_0x8(s_defaultDistance),
      field_0xC(s_defaultHeight), field_0x10(lbl_8056EE28), field_0x1C(lbl_8056EE34),
      field_0x28(0.0f) {}

Fn8040Vector3 UnkCameraModeParams_8000EBB0::fn_801C17D4() const {
    return field_0x40.fn_801C0F74();
}

/* Allocates the state (see field_0xB4), replaces the record at 0x0 with one built from the mode's
 * copy of the parameter block, and then sets the state's four floats to that copy's first four
 * floats at 0x4C and its vectors to the copy's vectors at 0x34 and 0x40. */
CameraModeFixLook2::CameraModeFixLook2(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xB4(new UnkFixLook2State_801C1804) {
    m_points = fn_8000B3B4(m_params);
    field_0xB4->field_0x0 = m_params.field_0x4C[0];
    field_0xB4->field_0x4 = m_params.field_0x4C[1];
    field_0xB4->field_0x8 = m_params.field_0x4C[2];
    field_0xB4->field_0xC = m_params.field_0x4C[3];
    field_0xB4->field_0x10 = m_params.fn_801C0F44();
    field_0xB4->field_0x1C = m_params.fn_801C17D4();
}

CameraModeFixLook2::~CameraModeFixLook2() {}

/* fn_8040FC78 gives the fraction along the segment from the vector at 0x0 of the mode's copy of
 * the parameter block to the state's field_0x10 of the point closest to the vector at 0x0 of the
 * object that fn_801C0B98 returns for the index at 0xA0 (1 when the segment's squared length is
 * below 0.0001). A fraction below 0 becomes 0, otherwise one above 1 becomes 1 (a NaN fraction
 * passes both comparisons and stays NaN). With the fraction, the end point is interpolated from
 * the copy's vector at 0xC to the state's field_0x1C and set with the current start point, the
 * height from field_0x4 to field_0xC and the distance from field_0x0 to field_0x8. The target
 * point is the object's vector at 0x0 plus its vector at 0x30 times the height; the start point
 * is the target point plus the distance times the unit direction from the end point to the target
 * point. When the target point is less than 1e-6 from the end point, fn_8040CE74 sets the
 * direction to the zero vector and the start point is the target point (for a finite distance).
 * Then passes the object's vector at 0x30 to fn_8000ACE4, runs the collision process, when the
 * shared pointer to it is not null, with the target point and the object's vector at 0x0, and
 * stores the fraction in the state's field_0x28. */
void CameraModeFixLook2::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    PJSCamera::PJSCameraTargetInfo *target =
        fn_801C0B98(UnkManager_80009548::Instance(), field_0xA0);
    const Fn8040Vector3 &segmentStart = fn_8000B398(&m_params);
    const Fn8040Vector3 &endFrom = fn_8000B37C(&m_params);
    const Fn8040Vector3 &segmentEnd = field_0xB4->field_0x10;
    const Fn8040Vector3 &endTo = field_0xB4->field_0x1C;
    Line segment(segmentStart, segmentEnd);
    float fraction;

    fn_8040FC78(&fraction, &segment, &target->field_0x0);
    if (fraction < 0.0f) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }

    Fn8040Vector3 end((endTo - endFrom) * fraction + endFrom);

    fn_8000A5D4(&m_points, &m_points.m_start, &end);

    float height =
        field_0xB4->field_0x4 + (field_0xB4->field_0xC - field_0xB4->field_0x4) * fraction;
    float distance =
        field_0xB4->field_0x0 + (field_0xB4->field_0x8 - field_0xB4->field_0x0) * fraction;
    Fn8040Vector3 point(target->field_0x0 + target->field_0x30 * height);
    Fn8040Vector3 offset(point - end);

    fn_8040CE74(&offset);
    fn_8040CE38(&offset, distance);
    SetPoints(point + offset, m_points.m_end);
    fn_8000ACE4(&m_points, target->field_0x30);

    if (m_process) {
        m_process->UnkSlot1(this, &point, &target->field_0x0);
    }

    field_0xB4->field_0x28 = fraction;
}

/* With bit 0x4 of the entry's flags set, empties the shared pointer to the collision process;
 * otherwise assigns it the shared pointer that fn_801C68E8 returns when bit 0x8 is set, or that
 * fn_801C6EB0 returns when it is clear. These factories allocate a ProcessDeltaMoveNoLook and a
 * ProcessRay2Eye; when the allocation fails they skip the constructor and return a shared pointer
 * to null (USA 0x801C6908, 0x801C6ED0), and UnkSlot1 then runs no process. */
void CameraModeFixLook2::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    if (entry->field_0x14 & 0x4) {
        m_process.reset();
    } else if (entry->field_0x14 & 0x8) {
        m_process = fn_801C68E8();
    } else {
        m_process = fn_801C6EB0();
    }
}

void CameraModeFixLook2::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixLook2::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeFixLook2(params, arg1);
}

int CameraModeFixLook2::UnkSlot0() {
    return 0xD;
}
