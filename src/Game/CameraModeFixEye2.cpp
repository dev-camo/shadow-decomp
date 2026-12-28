/* PJSCamera::CameraModeFixEye2 (described in Game/CameraModeFixEye2.h), USA (GUPE8P)
 * 0x801C0C9C-0x801C0FE0. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixEye2.h"
#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"

using PJSCamera::CameraModeFixEye2;
using PJSCamera::UnkFixEye2Segment_801C0F90;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::g_defaultEye;

UnkFixEye2Segment_801C0F90::UnkFixEye2Segment_801C0F90()
    : eye1(g_defaultEye), eye2(g_defaultEye), currentRate(0.0f) {}

/* Replaces the record at 0x0 with one built from the mode's copy of the parameter block and sets
 * the segment's ends to that block's eye and its m_extraEye. */
CameraModeFixEye2::CameraModeFixEye2(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(new UnkFixEye2Segment_801C0F90) {
    m_view = m_params.m_viewParam.GetView();
    field_0xAC->eye1 = m_params.m_viewParam.GetEye();
    field_0xAC->eye2 = m_params.GetExtraEye();
}

CameraModeFixEye2::~CameraModeFixEye2() {}

/* Sets the eye to the point of the segment closest to the vector at 0x0 of the target information
 * of the unit with the index at 0xA0, and the look point to that vector; sets the up direction to
 * the information's vector at 0x30 and stores the point's fraction along the segment, clamped to
 * [0, 1]. When the segment's squared length is below 0.0001, GetClosestPointOnSegment sets the
 * fraction to 1 (USA 0x8040FCEC-0x8040FCF4) and returns the first end plus the whole segment, so
 * the eye is the second end (the one the constructor takes from the parameter block's m_extraEye)
 * up to rounding, even when the first end is closer. */
void CameraModeFixEye2::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    const SonicteamUSA::System::Camera::CameraTargetInfo *target =
        CameraManager::Instance()->GetTargetInfo(field_0xA0);
    Line segment(field_0xAC->eye1, field_0xAC->eye2);
    float fraction;
    Vector3 eye;

    eye = GetClosestPointOnSegment(&fraction, &segment, &target->m_cameraTargetPos);
    if (fraction < 0.0f) {
        fraction = 0.0f;
    } else if (fraction > 1.0f) {
        fraction = 1.0f;
    }

    m_view.SetPoints(eye, target->m_cameraTargetPos);
    m_view.SetUp(target->field_0x30);
    field_0xAC->currentRate = fraction;
}

void CameraModeFixEye2::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {}

void CameraModeFixEye2::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixEye2::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFixEye2(params, arg1);
}

int CameraModeFixEye2::UnkSlot0() {
    return 12;
}
