/* PJSCamera::CameraModeFixLook2 (described in Game/CameraModeFixLook2.h), USA (GUPE8P)
 * 0x801C1328-0x801C1884. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLook2.h"
#include "Game/CameraRequest.h"
#include "Game/MetersToUnits.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"

using PJSCamera::CameraModeFixLook2;
using PJSCamera::UnkFixLook2State_801C1804;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::g_defaultEye;
using SonicteamUSA::System::Camera::g_defaultLook;

/* The defaults of the state's two pairs of floats (names inferred: UnkSlot1 uses the first pair as
 * the distance of the eye from the target point and the second as the target point's height along
 * the target's vector at 0x30). */
static const float s_defaultDistance = MetersToUnits(6.0f);
static const float s_defaultHeight = MetersToUnits(1.0f);

UnkFixLook2State_801C1804::UnkFixLook2State_801C1804()
    : behindOffset1(s_defaultDistance), headOffset1(s_defaultHeight),
      behindOffset2(s_defaultDistance), headOffset2(s_defaultHeight), field_0x10(g_defaultEye),
      field_0x1C(g_defaultLook), currentRate(0.0f) {}

/* Allocates the state (see field_0xB4), replaces the record at 0x0 with one built from the mode's
 * copy of the parameter block, and then sets the state's four floats to the first four of that
 * copy's m_float and its vectors to the copy's m_extraEye and m_extraLook. */
CameraModeFixLook2::CameraModeFixLook2(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xB4(new UnkFixLook2State_801C1804) {
    m_view = m_params.m_viewParam.GetView();
    field_0xB4->behindOffset1 = m_params.m_float[0];
    field_0xB4->headOffset1 = m_params.m_float[1];
    field_0xB4->behindOffset2 = m_params.m_float[2];
    field_0xB4->headOffset2 = m_params.m_float[3];
    field_0xB4->field_0x10 = m_params.GetExtraEye();
    field_0xB4->field_0x1C = m_params.GetExtraLook();
}

CameraModeFixLook2::~CameraModeFixLook2() {}

/* GetClosestPointOnSegment gives the fraction along the segment from the eye point of the mode's
 * copy of the parameter block to the state's field_0x10 of the point closest to the vector at 0x0
 * of the target information of the unit with the index at 0xA0 (1 when the segment's squared length
 * is below 0.0001). A fraction below 0 becomes 0, otherwise one above 1 becomes 1 (a NaN fraction
 * passes both comparisons and stays NaN). With the fraction, the look point is interpolated from
 * the copy's look point to the state's field_0x1C, the height from headOffset1 to headOffset2 and
 * the distance from behindOffset1 to behindOffset2. The target point is the information's vector at
 * 0x0 plus its vector at 0x30 times the height; the eye is the target point plus the distance times
 * the unit direction from the look point to the target point. When the target point is less than
 * 1e-6 from the look point, Vector3::Normalize sets the direction to the zero vector and the eye is
 * the target point (for a finite distance). Then sets the up direction to the information's vector
 * at 0x30, runs the collision process, when the shared pointer to it is not null, with the target
 * point and the information's vector at 0x0, and stores the fraction in the state's currentRate. */
void CameraModeFixLook2::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(field_0xA0);
    const Vector3 &segmentStart = m_params.m_viewParam.GetEye();
    const Vector3 &lookFrom = m_params.m_viewParam.GetLook();
    const Vector3 &segmentEnd = field_0xB4->field_0x10;
    const Vector3 &lookTo = field_0xB4->field_0x1C;
    Line segment(segmentStart, segmentEnd);
    float fraction;

    GetClosestPointOnSegment(&fraction, &segment, &target->m_cameraTargetPos);
    if (fraction < 0.0f) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }

    Vector3 look((lookTo - lookFrom) * fraction + lookFrom);

    m_view.SetLook(look);

    float height =
        field_0xB4->headOffset1 + (field_0xB4->headOffset2 - field_0xB4->headOffset1) * fraction;
    float distance = field_0xB4->behindOffset1 +
                     (field_0xB4->behindOffset2 - field_0xB4->behindOffset1) * fraction;
    Vector3 point(target->m_cameraTargetPos + target->field_0x30 * height);
    Vector3 offset(point - look);

    offset.Normalize();
    offset *= distance;
    SetPoints(point + offset, m_view.m_look);
    m_view.SetUp(target->field_0x30);

    if (m_process) {
        m_process->UnkSlot1(this, &point, &target->m_cameraTargetPos);
    }

    field_0xB4->currentRate = fraction;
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

CameraMode *CameraModeFixLook2::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFixLook2(params, arg1);
}

int CameraModeFixLook2::UnkSlot0() {
    return 0xD;
}
