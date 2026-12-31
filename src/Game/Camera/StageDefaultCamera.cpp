/* The default camera of the stages, USA (GUPE8P) 0x801CF36C-0x801CF520. File name inferred: the
 * North American Xbox release links the files of a folder in alphabetical order, and this one
 * (0x165420) stands behind StageCameraSystem.cpp there. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Camera/StageDefaultCamera.h"
#include "Game/Camera/CameraAdjustParam.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/PJSCameraIds.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::g_defaultEye;
using SonicteamUSA::System::Camera::g_defaultLook;
using SonicteamUSA::System::Camera::g_defaultRoll;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

namespace PJSCamera {

const int g_defaultCameraModeId = Mode::General;
int g_defaultCameraAdjustId = Adjust::LinerLocal;

const CameraModeParam g_defaultCameraModeParam =
    CameraModeParam(g_defaultEye, g_defaultLook, g_defaultRoll, g_defaultViewAngles, 1);
const CameraAdjustParam g_defaultCameraAdjustParam = CameraAdjustParam(0.2f);

StageDefaultCamera::StageDefaultCamera(int unitIndex) {
    m_mode = CreateCameraMode(g_defaultCameraModeId, &g_defaultCameraModeParam, unitIndex);
}

StageDefaultCamera::~StageDefaultCamera() {
    ReleaseCameraMode(m_mode);
}

} // namespace PJSCamera
