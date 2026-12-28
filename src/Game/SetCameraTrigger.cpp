/* The camera triggers of the stage camera manager, USA (GUPE8P) 0x801C88A8-0x801C8B30. File name
 * inferred: the North American Xbox release links the files of a folder in alphabetical order, and
 * this one (0x166320) stands behind SetCameraRange.cpp there. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/SetCameraTrigger.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerHistory.h"
#include "Game/SetCameraData.h"
#include "Game/UnkGravity_80293928.h"
#include "Game/SwitchManager.h"
#include "Game/CharaColliManager.h"
#include "Game/NearZero.h"

using Sonicteam::System::Geometry::Line;

UnkCameraTrigger_801C8AD0::UnkCameraTrigger_801C8AD0(UnkSetCameraData_801C7D58 *data)
    : m_data(data) {
    m_probe = fn_801C8470(&m_data->m_shape);
}

UnkCameraTrigger_801C8AD0::~UnkCameraTrigger_801C8AD0() {}

bool UnkCameraTrigger_801C8AD0::CheckHit(boost::shared_ptr<CharInfo> charInfo,
                                         const PJSCamera::PJSCameraTargetInfo *target,
                                         bool useSegment) {
    if (m_data->m_setFlag.Test(SET_CAMERA_BIT_USE_COM_ID) &&
        SwitchManager::Instance()->GetState(m_data->m_comId) != 1) {
        return false;
    }
    if (m_data->m_setFlag.Test(SET_CAMERA_BIT_ONLY_GRAVITY) &&
        !IsNearEqual(*Gravity::Utility::GetVector(m_data->m_modeParams.m_uint),
                     target->m_worldUp)) {
        return false;
    }

    if (m_data->m_shape.m_range == UnkCameraShape_801C886C::RANGE_PLANE) {
        if (useSegment) {
            boost::shared_ptr<Player::Player> player =
                boost::static_pointer_cast<Player::Player>(charInfo);
            Line segment(player->GetHistoryRecord(1)->position, player->m_position);

            return CharaColliManagerSingleton::Instance()->IsHit(&segment, m_probe, 0);
        }
    } else {
        UnkSphere_80021C04 sphere(&charInfo->m_position, 0.0f);

        return CharaColliManagerSingleton::Instance()->IsHit(&sphere, m_probe, 0);
    }
    return false;
}
