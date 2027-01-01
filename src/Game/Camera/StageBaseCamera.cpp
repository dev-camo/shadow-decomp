/* The base camera of the stages, USA (GUPE8P) 0x801C8CC4-0x801C9304. File name inferred: the North
 * American Xbox release links this part of the folder in alphabetical order, and this one
 * (0x160770) stands between ExternalCameraRequest.cpp and StageCameraManager.cpp there. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/StageBaseCamera.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Camera/SetCameraData.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

namespace PJSCamera {

StageBaseCamera::StageBaseCamera()
    : m_kind(KIND_DEFAULT), m_defaultMode(), m_defaultAdjustId(Adjust::Void),
      m_defaultAdjustParams(0), m_defaultRequestFlags(0), m_dataMode(), m_data(0), m_externalMode(),
      m_externalAdjustId(Adjust::Void), m_externalAdjustParams(0), m_externalRequestFlags(0),
      m_externalFlags(0) {
    m_defaultMode.reset();
    m_dataMode.reset();
    m_externalMode.reset();
}

StageBaseCamera::~StageBaseCamera() {
    ReleaseCameraMode(m_externalMode);
    ReleaseCameraMode(m_dataMode);
    ReleaseCameraMode(m_defaultMode);
}

void StageBaseCamera::SetData(const SetCameraData *data, int unitIndex) {
    m_dataMode = CreateCameraMode(data->m_mode, &data->m_modeParams, unitIndex);
    m_data = data;
    if (m_kind == KIND_DEFAULT) {
        m_kind = KIND_SET_CAMERA;
    }
}

void StageBaseCamera::SetExternal(boost::shared_ptr<CameraMode> mode, int adjustId,
                                  const CameraAdjustParam *adjustParams, u32 requestFlags,
                                  int flags) {
    if (m_kind == KIND_EXTERNAL) {
        ClearExternal(m_externalMode);
    }
    m_externalMode = mode;
    m_externalAdjustId = adjustId;
    m_externalAdjustParams = new CameraAdjustParam(*adjustParams);
    m_externalRequestFlags = requestFlags;
    m_externalFlags = flags;
    m_kind = KIND_EXTERNAL;
}

void StageBaseCamera::Clear() {
    ReleaseCameraMode(m_externalMode);
    m_externalAdjustId = Adjust::Void;
    if (m_externalAdjustParams) {
        delete m_externalAdjustParams;
        m_externalAdjustParams = 0;
    }
    ClearData();
    m_kind = KIND_DEFAULT;
}

void StageBaseCamera::ClearData() {
    ReleaseCameraMode(m_dataMode);
    m_data = 0;
    if (m_kind == KIND_SET_CAMERA) {
        m_kind = KIND_DEFAULT;
    }
}

bool StageBaseCamera::ClearExternal(boost::shared_ptr<CameraMode> mode) {
    if (m_externalMode && mode == m_externalMode) {
        ReleaseCameraMode(m_externalMode);
        m_externalAdjustId = Adjust::Void;
        if (m_externalAdjustParams) {
            delete m_externalAdjustParams;
            m_externalAdjustParams = 0;
        }
        if (m_dataMode) {
            m_kind = KIND_SET_CAMERA;
        } else {
            m_kind = KIND_DEFAULT;
        }
        return true;
    }
    return false;
}

void StageBaseCamera::SetDefault(boost::shared_ptr<CameraMode> mode, int adjustId,
                                 const CameraAdjustParam *adjustParams, u32 requestFlags) {
    m_defaultMode = mode;
    m_defaultAdjustId = adjustId;
    m_defaultAdjustParams = adjustParams;
    m_defaultRequestFlags = requestFlags;
}

boost::shared_ptr<CameraMode> StageBaseCamera::GetMode() const {
    if (m_kind == KIND_EXTERNAL) {
        return m_externalMode;
    }
    if (m_kind == KIND_SET_CAMERA) {
        return m_dataMode;
    }
    return m_defaultMode;
}

int StageBaseCamera::GetAdjustId() const {
    if (m_kind == KIND_EXTERNAL) {
        return m_externalAdjustId;
    }
    if (m_kind == KIND_SET_CAMERA) {
        return m_data->m_adjustId;
    }
    return m_defaultAdjustId;
}

const CameraAdjustParam *StageBaseCamera::GetAdjustParams() const {
    if (m_kind == KIND_EXTERNAL) {
        return m_externalAdjustParams;
    }
    if (m_kind == KIND_SET_CAMERA) {
        return &m_data->m_adjustParams;
    }
    return m_defaultAdjustParams;
}

u32 StageBaseCamera::GetRequestFlags() const {
    if (m_kind == KIND_EXTERNAL) {
        return m_externalRequestFlags;
    }
    if (m_kind == KIND_SET_CAMERA) {
        return m_data->GetRequestFlags();
    }
    return m_defaultRequestFlags;
}

} // namespace PJSCamera
