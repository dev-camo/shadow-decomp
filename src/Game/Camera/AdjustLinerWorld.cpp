/* PJSCamera::AdjustLinerWorld (described in AdjustLinerWorld.h), USA (GUPE8P)
 * 0x801CFB28-0x801CFCCC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/AdjustLinerWorld.h"
#include "Game/Camera/CameraAdjust.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Math/Geometry.h"

using PJSCamera::AdjustLinerWorld;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;

AdjustLinerWorld::~AdjustLinerWorld() {}

void AdjustLinerWorld::OnStart(const CameraView *, CameraMode *) {}

void AdjustLinerWorld::AdjustPoints(CameraMode *mode, float) {
    const Vector3 &fromEye = m_startView.m_eye;
    const Vector3 &fromLook = m_startView.m_look;
    float toRoll = mode->m_view.GetAngles().z;
    float fromRoll = m_startView.GetAngles().z;
    float roll = fromRoll + (toRoll - fromRoll) * m_positionRate;
    Vector3 eye(mode->m_view.m_eye - fromEye);
    Vector3 look(mode->m_view.m_look - fromLook);

    eye *= m_positionRate;
    look *= m_positionRate;
    m_view.SetPoints(eye + fromEye, look + fromLook, roll);
}

CameraAdjust *AdjustLinerWorld::Create(const CameraAdjustParam &params) {
    return new AdjustLinerWorld(params);
}

int AdjustLinerWorld::GetId() {
    return Adjust::LinerWorld;
}
