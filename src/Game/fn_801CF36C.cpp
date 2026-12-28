/* Camera default parameter globals and helper holder (class and original file name unknown;
 * placeholder names after USA addresses): defines the default mode/camera parameters initialized
 * before main (USA 0x801CF424) and the UnkModeHolder_801CF3C0 wrapper (USA 0x801CF36C, 0x801CF3C0)
 * that creates and releases camera mode 10. */
#include "Game/fn_801CF36C.h"
#include "Game/CameraMode.h"
#include "Game/ExternalCameraRequest.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraModeParam;

const int g_unk805F5D18 = 10;
int g_unk805E87D8 = 2;

const CameraModeParam lbl_805812E4 =
    CameraModeParam(lbl_8056EE28, lbl_8056EE34, g_unk805F1708, g_unk805EDFA8, 1);
const CameraAdjustParam lbl_8058135C = CameraAdjustParam(0.2f);

UnkModeHolder_801CF3C0::UnkModeHolder_801CF3C0(int arg) {
    m_mode = fn_8026F6A4(10, &lbl_805812E4, arg);
}

UnkModeHolder_801CF3C0::~UnkModeHolder_801CF3C0() {
    fn_8026F684(m_mode);
}
