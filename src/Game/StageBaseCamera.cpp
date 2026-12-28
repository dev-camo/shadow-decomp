/* The three camera sources of the stage camera manager, USA (GUPE8P) 0x801C8CC4-0x801C9304. File
 * name inferred: the North American Xbox release links the files of a folder in alphabetical order,
 * and this one (0x160770) stands between ExternalCameraRequest.cpp and StageCameraManager.cpp
 * there. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/StageBaseCamera.h"
#include "Game/CameraMode.h"
#include "Game/SetCameraData.h"

using PJSCamera::SetCameraData;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::ReleaseCameraMode;

UnkCameraSources_801C9200::UnkCameraSources_801C9200()
    : m_state(0), m_defaultMode(), field_0xC(-1), m_defaultParams(0), m_defaultFlags(0),
      m_dataMode(), m_data(0), m_externalMode(), field_0x2C(-1), m_externalParams(0),
      m_externalFlags(0), field_0x38(0) {
    m_defaultMode.reset();
    m_dataMode.reset();
    m_externalMode.reset();
}

UnkCameraSources_801C9200::~UnkCameraSources_801C9200() {
    ReleaseCameraMode(m_externalMode);
    ReleaseCameraMode(m_dataMode);
    ReleaseCameraMode(m_defaultMode);
}

void UnkCameraSources_801C9200::SetData(const SetCameraData *data, int index) {
    m_dataMode = CreateCameraMode(data->m_mode, &data->m_modeParams, index);
    m_data = data;
    if (m_state == 0) {
        m_state = 1;
    }
}

void UnkCameraSources_801C9200::SetExternal(boost::shared_ptr<CameraMode> mode, int arg1,
                                            const CameraAdjustParam *params, u32 flags, int arg4) {
    if (m_state == 2) {
        ClearExternal(m_externalMode);
    }
    m_externalMode = mode;
    field_0x2C = arg1;
    m_externalParams = new CameraAdjustParam(*params);
    m_externalFlags = flags;
    field_0x38 = arg4;
    m_state = 2;
}

void UnkCameraSources_801C9200::Clear() {
    /* Original behaviour: the steps repeat those of ClearExternal (without its checks) and of
     * ClearData, including ClearData's conditional reset of m_state just before m_state is set to
     * 0 (the load, compare and conditional store are in the original at 0x801C8FEC-0x801C8FF8). */
    ReleaseCameraMode(m_externalMode);
    field_0x2C = -1;
    if (m_externalParams != 0) {
        delete m_externalParams;
        m_externalParams = 0;
    }
    ReleaseCameraMode(m_dataMode);
    m_data = 0;
    if (m_state == 1) {
        m_state = 0;
    }
    m_state = 0;
}

void UnkCameraSources_801C9200::ClearData() {
    ReleaseCameraMode(m_dataMode);
    m_data = 0;
    if (m_state == 1) {
        m_state = 0;
    }
}

bool UnkCameraSources_801C9200::ClearExternal(boost::shared_ptr<CameraMode> mode) {
    if (m_externalMode && mode == m_externalMode) {
        ReleaseCameraMode(m_externalMode);
        field_0x2C = -1;
        if (m_externalParams != 0) {
            delete m_externalParams;
            m_externalParams = 0;
        }
        if (m_dataMode) {
            m_state = 1;
        } else {
            m_state = 0;
        }
        return true;
    }
    return false;
}

void UnkCameraSources_801C9200::SetDefault(boost::shared_ptr<CameraMode> mode, int arg1,
                                           const CameraAdjustParam *params, u32 flags) {
    m_defaultMode = mode;
    field_0xC = arg1;
    m_defaultParams = params;
    m_defaultFlags = flags;
}

boost::shared_ptr<CameraMode> UnkCameraSources_801C9200::GetMode() const {
    if (m_state == 2) {
        return m_externalMode;
    }
    if (m_state == 1) {
        return m_dataMode;
    }
    return m_defaultMode;
}

int UnkCameraSources_801C9200::fn_801C8D94() const {
    if (m_state == 2) {
        return field_0x2C;
    }
    if (m_state == 1) {
        return m_data->m_adjustId;
    }
    return field_0xC;
}

const CameraAdjustParam *UnkCameraSources_801C9200::GetParams() const {
    if (m_state == 2) {
        return m_externalParams;
    }
    if (m_state == 1) {
        return &m_data->m_adjustParams;
    }
    return m_defaultParams;
}

u32 UnkCameraSources_801C9200::GetFlags() const {
    if (m_state == 2) {
        return m_externalFlags;
    }
    if (m_state == 1) {
        return m_data->GetRequestFlags();
    }
    return m_defaultFlags;
}
