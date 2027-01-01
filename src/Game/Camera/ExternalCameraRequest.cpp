/* The constructor and the destructor of PJSCamera::ExternalCameraRequest, USA (GUPE8P)
 * 0x801C8B30-0x801C8CC4. File name inferred from the class: the North American Xbox release links
 * this part of the folder in alphabetical order, and this one (0x160640) stands in front of
 * StageBaseCamera.cpp there. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Camera/CameraMode.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

namespace PJSCamera {

ExternalCameraRequest::ExternalCameraRequest(boost::shared_ptr<CameraMode> mode, int flags,
                                             int adjustId, const CameraAdjustParam *adjustParams,
                                             int returnAdjustId,
                                             const CameraAdjustParam *returnAdjustParams,
                                             int returnFlags)
    : m_mode(mode), m_flags(flags), m_adjustId(adjustId), m_returnAdjustId(returnAdjustId),
      m_returnFlags(returnFlags) {
    if (adjustParams) {
        m_adjustParams = *adjustParams;
    }
    if (returnAdjustParams) {
        m_returnAdjustParams = *returnAdjustParams;
    }
}

ExternalCameraRequest::~ExternalCameraRequest() {
    ReleaseCameraMode(m_mode);
}

} // namespace PJSCamera
