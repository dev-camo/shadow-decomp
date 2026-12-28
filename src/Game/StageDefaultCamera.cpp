/* Camera default parameter globals and helper holder (class unknown; placeholder names after USA
 * addresses). File name inferred: the North American Xbox release links the files of a folder in
 * alphabetical order, and this one (0x165420) stands behind StageCameraSystem.cpp there. Defines
 * the default mode/camera parameters initialized before main (USA 0x801CF424) and the
 * UnkModeHolder_801CF3C0 wrapper (USA 0x801CF36C, 0x801CF3C0) that creates and releases a camera
 * mode of the kind PJSCamera::Mode::General. */
#include "Game/StageDefaultCamera.h"
#include "Game/CameraMode.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/PJSCameraIds.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::g_defaultEye;
using SonicteamUSA::System::Camera::g_defaultLook;
using SonicteamUSA::System::Camera::g_defaultRoll;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

const int g_unk805F5D18 = PJSCamera::Mode::General;
int g_unk805E87D8 = PJSCamera::Adjust::LinerLocal;

const CameraModeParam lbl_805812E4 =
    CameraModeParam(g_defaultEye, g_defaultLook, g_defaultRoll, g_defaultViewAngles, 1);
const CameraAdjustParam lbl_8058135C = CameraAdjustParam(0.2f);

UnkModeHolder_801CF3C0::UnkModeHolder_801CF3C0(int arg) {
    m_mode = CreateCameraMode(PJSCamera::Mode::General, &lbl_805812E4, arg);
}

UnkModeHolder_801CF3C0::~UnkModeHolder_801CF3C0() {
    ReleaseCameraMode(m_mode);
}
