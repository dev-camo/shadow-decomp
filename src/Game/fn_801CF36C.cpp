/* Camera default parameter globals and helper holder (class and original file name unknown;
 * placeholder names after USA addresses): defines the default mode/camera parameters initialized
 * before main (USA 0x801CF424) and the UnkModeHolder_801CF3C0 wrapper (USA 0x801CF36C, 0x801CF3C0)
 * that creates and releases camera mode 10. */
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

const int g_unk805F5D18 = 10;
int g_unk805E87D8 = 2;

const UnkCameraModeParams_8000EBB0 lbl_805812E4 =
    UnkCameraModeParams_8000EBB0(lbl_8056EE28, lbl_8056EE34, g_unk805F1708, g_unk805EDFA8, 1);
const UnkCameraParams_8000B31C lbl_8058135C = UnkCameraParams_8000B31C(0.2f);

class UnkModeHolder_801CF3C0 {
  public:
    UnkModeHolder_801CF3C0(int arg);
    ~UnkModeHolder_801CF3C0();

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
};
CHECK_SIZEOF(UnkModeHolder_801CF3C0, 0x8);

UnkModeHolder_801CF3C0::UnkModeHolder_801CF3C0(int arg) {
    m_mode = fn_8026F6A4(10, &lbl_805812E4, arg);
}

UnkModeHolder_801CF3C0::~UnkModeHolder_801CF3C0() {
    fn_8026F684(m_mode);
}
