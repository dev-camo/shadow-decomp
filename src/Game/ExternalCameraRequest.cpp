/* The constructor and the destructor of PJSCamera::ExternalCameraRequest, USA (GUPE8P)
 * 0x801C8B30-0x801C8CC4. File name inferred from the class: the North American Xbox release links
 * the files of a folder in alphabetical order, and this one (0x160640) stands in front of
 * StageBaseCamera.cpp there. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/ExternalCameraRequest.h"
#include "Game/CameraMode.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

namespace PJSCamera {

ExternalCameraRequest::ExternalCameraRequest(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                                             const CameraAdjustParam *arg3, int arg4,
                                             const CameraAdjustParam *arg5, int arg6)
    : m_mode(mode), field_0x8(arg1), field_0xC(arg2), field_0x3C(arg4), field_0x6C(arg6) {
    if (arg3 != 0) {
        field_0x10 = *arg3;
    }
    if (arg5 != 0) {
        field_0x40 = *arg5;
    }
}

ExternalCameraRequest::~ExternalCameraRequest() {
    ReleaseCameraMode(m_mode);
}

} // namespace PJSCamera
