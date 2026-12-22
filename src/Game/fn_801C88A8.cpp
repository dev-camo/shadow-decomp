/* The camera trigger and camera source classes of the stage camera manager, and
 * PJSCamera::ExternalCameraRequest's constructor and destructor (file name unknown). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/fn_801C88A8.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/UnkGravity_80293928.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8000AD08_near_equal.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraMode;

UnkCameraSources_801C9200::UnkCameraSources_801C9200()
    : m_state(0), m_defaultMode(), field_0xC(-1), m_defaultParams(0), m_defaultFlags(0),
      m_dataMode(), m_data(0), m_externalMode(), field_0x2C(-1), m_externalParams(0),
      m_externalFlags(0), field_0x38(0) {
    m_defaultMode.reset();
    m_dataMode.reset();
    m_externalMode.reset();
}

UnkCameraSources_801C9200::~UnkCameraSources_801C9200() {
    fn_8026F684(m_externalMode);
    fn_8026F684(m_dataMode);
    fn_8026F684(m_defaultMode);
}

void UnkCameraSources_801C9200::SetData(const UnkSetCameraData_801C7D58 *data, int index) {
    m_dataMode = fn_8026F6A4(data->field_0x4, &data->m_modeParams, index);
    m_data = data;
    if (m_state == 0) {
        m_state = 1;
    }
}

void UnkCameraSources_801C9200::SetExternal(boost::shared_ptr<CameraMode> mode, int arg1,
                                            const UnkCameraParams_8000B31C *params, u32 flags,
                                            int arg4) {
    if (m_state == 2) {
        ClearExternal(m_externalMode);
    }
    m_externalMode = mode;
    field_0x2C = arg1;
    m_externalParams = new UnkCameraParams_8000B31C(*params);
    m_externalFlags = flags;
    field_0x38 = arg4;
    m_state = 2;
}

void UnkCameraSources_801C9200::Clear() {
    /* Original behaviour: the steps repeat those of ClearExternal (without its checks) and of
     * ClearData, including ClearData's conditional reset of m_state just before m_state is set to
     * 0 (the load, compare and conditional store are in the original at 0x801C8FEC-0x801C8FF8). */
    fn_8026F684(m_externalMode);
    field_0x2C = -1;
    if (m_externalParams != 0) {
        delete m_externalParams;
        m_externalParams = 0;
    }
    fn_8026F684(m_dataMode);
    m_data = 0;
    if (m_state == 1) {
        m_state = 0;
    }
    m_state = 0;
}

void UnkCameraSources_801C9200::ClearData() {
    fn_8026F684(m_dataMode);
    m_data = 0;
    if (m_state == 1) {
        m_state = 0;
    }
}

bool UnkCameraSources_801C9200::ClearExternal(boost::shared_ptr<CameraMode> mode) {
    if (m_externalMode && mode == m_externalMode) {
        fn_8026F684(m_externalMode);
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
                                           const UnkCameraParams_8000B31C *params, u32 flags) {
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
        return m_data->field_0xC;
    }
    return field_0xC;
}

const UnkCameraParams_8000B31C *UnkCameraSources_801C9200::GetParams() const {
    if (m_state == 2) {
        return m_externalParams;
    }
    if (m_state == 1) {
        return &m_data->m_cameraParams;
    }
    return m_defaultParams;
}

u32 UnkCameraSources_801C9200::GetFlags() const {
    if (m_state == 2) {
        return m_externalFlags;
    }
    if (m_state == 1) {
        const UnkBitFlags_80014E04 &dataFlags = m_data->field_0x10;
        u32 flags = 0;

        if (dataFlags.Test(5)) {
            flags |= 0x1;
        }
        if (dataFlags.Test(7)) {
            flags |= 0x4;
        }
        if (dataFlags.Test(8)) {
            flags |= 0x8;
        }
        return flags;
    }
    return m_defaultFlags;
}

namespace PJSCamera {

ExternalCameraRequest::ExternalCameraRequest(boost::shared_ptr<CameraMode> mode, int arg1, int arg2,
                                             const UnkCameraParams_8000B31C *arg3, int arg4,
                                             const UnkCameraParams_8000B31C *arg5, int arg6)
    : m_mode(mode), field_0x8(arg1), field_0xC(arg2), field_0x3C(arg4), field_0x6C(arg6) {
    if (arg3 != 0) {
        field_0x10 = *arg3;
    }
    if (arg5 != 0) {
        field_0x40 = *arg5;
    }
}

ExternalCameraRequest::~ExternalCameraRequest() {
    fn_8026F684(m_mode);
}

} // namespace PJSCamera

UnkCameraTrigger_801C8AD0::UnkCameraTrigger_801C8AD0(UnkSetCameraData_801C7D58 *data)
    : m_data(data) {
    m_probe = fn_801C8470(&m_data->m_shape);
}

UnkCameraTrigger_801C8AD0::~UnkCameraTrigger_801C8AD0() {}

bool UnkCameraTrigger_801C8AD0::CheckHit(boost::shared_ptr<CharInfo> charInfo,
                                         const PJSCamera::PJSCameraTargetInfo *target,
                                         bool useSegment) {
    if (m_data->field_0x10.Test(2) &&
        fn_8016904C(UnkManager_800CB69C::Instance(), m_data->field_0x18) != 1) {
        return false;
    }
    if (m_data->field_0x10.Test(6) &&
        !fn_8000AD08(fn_80293B60(m_data->m_modeParams.field_0x28), &target->field_0x30)) {
        return false;
    }

    if (m_data->m_shape.m_type == 4) {
        if (useSegment) {
            boost::shared_ptr<Player::Player> player =
                boost::static_pointer_cast<Player::Player>(charInfo);
            Line segment(fn_80078CEC(player.get(), 1)->field_0xC, player->m_position);

            return fn_800C6174(WorldSingleton::Instance(), &segment, m_probe, 0);
        }
    } else {
        UnkSphere_80021C04 sphere(&charInfo->m_position, 0.0f);

        return fn_800C5878(WorldSingleton::Instance(), &sphere, m_probe, 0);
    }
    return false;
}
