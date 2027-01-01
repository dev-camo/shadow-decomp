/* Distance and range for positional sound effects. The compiler emits the definitions in
 * reverse order with deferred inlining. */
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerManage.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/IsndAudioTableUnit.h"
#include "Game/Sound/SoundEffectRange.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

float GetRange(const SE_TABLE *entry) {
    if (entry->range == 0) {
        return 400.0f;
    }
    return 100.0f * entry->range;
}

float GetDistanceFromOffsetVolume(const Vector3 *position) {
    if (g_gameState.currentStage.isTwoPlayer) {
        float distance0 = 9999999.0f;
        float distance1 = distance0;

        {
            boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
            if (boost::shared_ptr<CharInfo> character = player.lock()) {
                distance0 = (character->m_position - *position).Length();
            }
        }
        {
            boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player2Id);
            if (boost::shared_ptr<CharInfo> character = player.lock()) {
                distance1 = (character->m_position - *position).Length();
            }
        }

        if (distance0 < distance1) {
            return distance0;
        }
        return distance1;
    }

    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    if (boost::shared_ptr<CharInfo> character = player.lock()) {
        return (character->m_position - *position).Length();
    }
    return 0.0f;
}
