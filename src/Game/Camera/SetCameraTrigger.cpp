/* The triggers of the set cameras, USA (GUPE8P) 0x801C88A8-0x801C8B30. File name inferred: the
 * North American Xbox release links this part of the folder in alphabetical order, and this one
 * (0x166320) stands behind SetCameraRange.cpp there. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Camera/SetCameraTrigger.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerHistory.h"
#include "Game/Camera/SetCameraData.h"
#include "Game/Common/Gravity.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/NearZero.h"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;

namespace PJSCamera {

SetCameraTrigger::SetCameraTrigger(SetCameraData *data) : m_data(data) {
    m_colli = m_data->m_range.CreateColli();
}

SetCameraTrigger::~SetCameraTrigger() {}

bool SetCameraTrigger::CheckHit(boost::shared_ptr<CharInfo> charInfo,
                                const PJSCameraTargetInfo *target, bool testPlanes) {
    if (m_data->m_setFlag.Test(SetCameraData::FLAG_USE_COM_ID) &&
        SwitchManager::Instance()->GetState(m_data->m_comId) != 1) {
        return false;
    }
    if (m_data->m_setFlag.Test(SetCameraData::FLAG_ONLY_GRAVITY) &&
        !IsNearEqual(*Gravity::Utility::GetVector(m_data->m_modeParams.m_uint),
                     target->m_worldUp)) {
        return false;
    }

    if (m_data->m_range.m_type == SetCameraRange::TYPE_PLANE) {
        if (testPlanes) {
            boost::shared_ptr<Player::Player> player =
                boost::static_pointer_cast<Player::Player>(charInfo);
            Line segment(player->GetHistoryRecord(1)->position, player->m_position);

            return CharaColliManagerSingleton::Instance()->IsHit(&segment, m_colli, 0);
        }
    } else {
        Sphere sphere(&charInfo->m_position, 0.0f);

        return CharaColliManagerSingleton::Instance()->IsHit(&sphere, m_colli, 0);
    }
    return false;
}

} // namespace PJSCamera
