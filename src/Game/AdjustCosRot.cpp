/* PJSCamera::AdjustCosRot (described in Game/AdjustCosRot.h), USA (GUPE8P) 0x80358BC8-0x803591B4.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/AdjustCosRot.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/NearZero.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/SharedConstants.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::AdjustCosRot;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraSnapshot;
using SonicteamUSA::System::Camera::CameraView;

CameraSnapshot::CameraSnapshot() : field_0x34(g_zeroVector), field_0x40(g_zeroVector) {}

CameraSnapshot::~CameraSnapshot() {}

/* Interpolates from from to to by t: the parts along axis linearly, the parts across it by
 * rotating from's towards to's and interpolating the length. When either perpendicular part is
 * shorter than 0.01, the result's perpendicular part is to's. When the two perpendicular parts
 * are parallel, the rotation axis is axis. axis must be of unit length (name inferred). */
static Vector3 RotateLerp(const Vector3 &from, const Vector3 &to, float t, const Vector3 &axis) {
    Vector3 fromParallel;
    Vector3 fromPerpendicular;
    Vector3 toParallel;
    Vector3 toPerpendicular;
    Vector3 parallel;
    Vector3 perpendicular;

    SplitVector(&fromParallel, &fromPerpendicular, from, axis);
    SplitVector(&toParallel, &toPerpendicular, to, axis);
    parallel = LerpVector(&fromParallel, &toParallel, t);

    float fromLength = fromPerpendicular.Length();
    float length = fromLength + (toPerpendicular.Length() - fromLength) * t;
    if (!IsNearZero(fromPerpendicular) && !IsNearZero(toPerpendicular)) {
        fromPerpendicular.Normalize();
        toPerpendicular.Normalize();
        Vector3 rotationAxis(Cross(fromPerpendicular, toPerpendicular));
        if (IsNearZero(rotationAxis)) {
            rotationAxis = axis;
        }
        rotationAxis.Normalize();
        float angle = AngleBetween(&fromPerpendicular, &toPerpendicular);
        perpendicular = AxisAngleToMatrix(rotationAxis, angle * t) * fromPerpendicular;
        perpendicular *= length;
    } else {
        perpendicular = toPerpendicular;
    }
    return perpendicular + parallel;
}

AdjustCosRot::AdjustCosRot(const CameraAdjustParam &params) : CameraAdjust(params) {}

AdjustCosRot::~AdjustCosRot() {}

void AdjustCosRot::UnkSlot1(const CameraView *, CameraMode *mode) {
    const CameraSnapshot &part = CameraManager::Instance()->GetField0xF8(mode->field_0xA0);

    m_startOffset = field_0x30.m_start - part.field_0x40;
    m_direction = field_0x30.m_end - field_0x30.m_start;
    m_distance = m_direction.Length();
    m_direction.Normalize();
}

/* With t the fraction m_positionRate. When the character info that PlayerManager::GetPlayerByUser
 * returns for the mode's word at 0xA0 still exists, and with p the vector at 0x0 of the target
 * information of the camera unit with that index: the offset of the start point from p and the
 * direction to the end point are each interpolated with RotateLerp about the up direction of the
 * record at 0x64, from m_startOffset and m_direction to the mode's, and the direction is scaled to
 * m_distance interpolated to the mode's distance. Otherwise the mode's points are used unchanged
 * and the target information is not read. In both cases the roll is interpolated by t from the
 * record at 0x30 to the mode, and the results go into the record at 0x64. The first path requires
 * the unit and its target information to exist, as in AdjustLinerLocal. */
void AdjustCosRot::UnkSlot2(CameraMode *mode, float) {
    Vector3 start;
    Vector3 direction;
    const Vector3 &modeStart = mode->m_points.m_start;
    float value = field_0x30.m_roll + (mode->m_points.m_roll - field_0x30.m_roll) * m_positionRate;
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(mode->field_0xA0).lock();

    if (character) {
        const SonicteamUSA::System::Camera::CameraTargetInfo *target =
            CameraManager::Instance()->GetTargetInfo(mode->field_0xA0);
        Vector3 offset(modeStart - target->m_cameraTargetPos);

        start = RotateLerp(m_startOffset, offset, m_positionRate, field_0x64.GetUp()) +
                target->m_cameraTargetPos;
        Vector3 span(mode->m_points.m_end - modeStart);
        float spanLength = span.Length();
        float length = m_distance + (spanLength - m_distance) * m_positionRate;
        span.Normalize();
        direction = RotateLerp(m_direction, span, m_positionRate, field_0x64.GetUp());
        direction.Normalize();
        direction *= length;
        field_0x64.SetPoints(start, start + direction, value);
    } else {
        field_0x64.SetPoints(modeStart, mode->m_points.m_end, value);
    }
}

/* fn_8000ADD0 passes the accumulated m_currentSec as arg0 and the m_sec of m_params as arg1,
 * and calls this only while field_0xA4 is 1. fn_8000AF74 sets field_0xA4 to 2 when that float is
 * less than or equal to 0.0f, so arg1 is positive here and the division is not by zero. */
float AdjustCosRot::UnkSlot3(float arg0, float arg1) {
    float wave = std::cos(g_pi * (arg0 / arg1));
    return 1.0f - 0.5f * (1.0f + wave);
}

CameraAdjust *AdjustCosRot::Create(const CameraAdjustParam &params) {
    return new AdjustCosRot(params);
}

int AdjustCosRot::UnkSlot0() {
    return 4;
}
