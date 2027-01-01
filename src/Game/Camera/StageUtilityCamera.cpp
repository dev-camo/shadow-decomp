/* The utility camera of the stages, USA (GUPE8P) 0x801CF520-0x801CF750. File name inferred: the
 * North American Xbox release links this part of the folder in alphabetical order, and this one
 * (0x165540) stands behind StageDefaultCamera.cpp there. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Camera/StageUtilityCamera.h"
#include "Game/Camera/CameraAdjustParam.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/StageCameraManager.h"
#include "Game/Camera/StageDefaultCamera.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::CreateCameraRequest;
using SonicteamUSA::System::Camera::ReleaseCameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraRequest;

namespace PJSCamera {

static float s_adjustSec = 0.25f;

StageUtilityCamera::StageUtilityCamera(int unitIndex) : m_active(false) {
    m_request.reset();
    m_mode = CreateCameraMode(g_defaultCameraModeId, &g_defaultCameraModeParam, unitIndex);
}

StageUtilityCamera::~StageUtilityCamera() {
    ReleaseCameraRequest(m_request);
    ReleaseCameraMode(m_mode);
}

void StageUtilityCamera::Activate() {
    if (HasRequest() == false) {
        CameraAdjustParam params(s_adjustSec);
        m_request = CreateCameraRequest(m_mode, StageCameraManager::PRIORITY_UTILITY,
                                        g_defaultCameraAdjustId, &params, 0);
        m_active = true;
    }
}

void StageUtilityCamera::Deactivate() {
    ReleaseCameraRequest(m_request);
    m_active = false;
}

} // namespace PJSCamera
