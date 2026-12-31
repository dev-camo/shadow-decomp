/* PJSCamera::AdjustLinerLocal (described in AdjustLinerLocal.h), USA (GUPE8P)
 * 0x801CF750-0x801CFB28. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/AdjustLinerLocal.h"
#include "Game/Camera/CameraAdjust.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::AdjustLinerLocal;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraSnapshot;
using SonicteamUSA::System::Camera::CameraView;

AdjustLinerLocal::AdjustLinerLocal(const CameraAdjustParam &params) : CameraAdjust(params) {}

AdjustLinerLocal::~AdjustLinerLocal() {}

void AdjustLinerLocal::OnStart(const CameraView *, CameraMode *mode) {
    const CameraSnapshot &snapshot = CameraManager::Instance()->GetSnapshot(mode->GetUnitIndex());

    m_startOffset = m_startView.GetEye() - snapshot.targetPosition;
    m_direction = m_startView.GetLook() - m_startView.GetEye();
    m_distance = m_direction.Length();
    m_direction.Normalize();
}

/* The offset of the eye from the target, the direction to the look point and the distance to it are
 * interpolated separately. Without a player for the mode's unit the mode's points are taken at
 * once. The unit's target information must not be null. */
void AdjustLinerLocal::AdjustPoints(CameraMode *mode, float) {
    Vector3 eye;
    Vector3 direction;
    const Vector3 &modeEye = mode->m_view.GetEye();
    const Vector3 &modeLook = mode->m_view.GetLook();
    float roll = m_startView.m_roll + (mode->m_view.m_roll - m_startView.m_roll) * m_positionRate;
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(mode->GetUnitIndex()).lock();

    if (character) {
        const SonicteamUSA::System::Camera::CameraTargetInfo *target =
            CameraManager::Instance()->GetTargetInfo(mode->GetUnitIndex());
        Vector3 offset(modeEye - target->m_cameraTargetPos);

        eye = m_startOffset * (1.0f - m_positionRate) + offset * m_positionRate +
              target->m_cameraTargetPos;
        Vector3 span(modeLook - modeEye);
        float spanLength = span.Length();
        float length = m_distance * (1.0f - m_positionRate) + spanLength * m_positionRate;
        span.Normalize();
        direction = m_direction * (1.0f - m_positionRate) + span * m_positionRate;
        direction.Normalize();
        direction *= length;
        m_view.SetPoints(eye, eye + direction, roll);
        return;
    }
    m_view.SetPoints(modeEye, modeLook, roll);
}

CameraAdjust *AdjustLinerLocal::Create(const CameraAdjustParam &params) {
    return new AdjustLinerLocal(params);
}

int AdjustLinerLocal::GetId() {
    return Adjust::LinerLocal;
}
