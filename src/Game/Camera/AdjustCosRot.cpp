/* PJSCamera::AdjustCosRot (described in AdjustCosRot.h), USA (GUPE8P) 0x80358BC8-0x803591B4.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Camera/AdjustCosRot.h"
#include "Game/Camera/CameraAdjust.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/NearZero.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::AdjustCosRot;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraSnapshot;
using SonicteamUSA::System::Camera::CameraView;

CameraSnapshot::CameraSnapshot() : eyeVelocity(g_zeroVector), targetPosition(g_zeroVector) {}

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

void AdjustCosRot::OnStart(const CameraView *, CameraMode *mode) {
    const CameraSnapshot &snapshot = CameraManager::Instance()->GetSnapshot(mode->GetUnitIndex());

    m_startOffset = m_startView.GetEye() - snapshot.targetPosition;
    m_direction = m_startView.GetLook() - m_startView.GetEye();
    m_distance = m_direction.Length();
    m_direction.Normalize();
}

/* As AdjustLinerLocal's, but the offset of the eye and the direction to the look point are turned
 * about the up direction (RotateLerp). */
void AdjustCosRot::AdjustPoints(CameraMode *mode, float) {
    Vector3 eye;
    Vector3 direction;
    const Vector3 &modeEye = mode->m_view.m_eye;
    float roll = m_startView.m_roll + (mode->m_view.m_roll - m_startView.m_roll) * m_positionRate;
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(mode->m_unitIndex).lock();

    if (character) {
        const SonicteamUSA::System::Camera::CameraTargetInfo *target =
            CameraManager::Instance()->GetTargetInfo(mode->m_unitIndex);
        Vector3 offset(modeEye - target->m_cameraTargetPos);

        eye = RotateLerp(m_startOffset, offset, m_positionRate, m_view.GetUp()) +
              target->m_cameraTargetPos;
        Vector3 span(mode->m_view.m_look - modeEye);
        float spanLength = span.Length();
        float length = m_distance + (spanLength - m_distance) * m_positionRate;
        span.Normalize();
        direction = RotateLerp(m_direction, span, m_positionRate, m_view.GetUp());
        direction.Normalize();
        direction *= length;
        m_view.SetPoints(eye, eye + direction, roll);
    } else {
        m_view.SetPoints(modeEye, mode->m_view.m_look, roll);
    }
}

/* sec is positive here: the start marks a part with a time of 0 or less as done. */
float AdjustCosRot::GetPositionRate(float currentSec, float sec) {
    float wave = std::cos(g_pi * (currentSec / sec));
    return 1.0f - 0.5f * (1.0f + wave);
}

CameraAdjust *AdjustCosRot::Create(const CameraAdjustParam &params) {
    return new AdjustCosRot(params);
}

int AdjustCosRot::GetId() {
    return Adjust::CosRot;
}
