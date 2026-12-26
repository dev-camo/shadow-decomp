/* Player list management. The filename is inferred from Player::PlayerManageUnit's RTTI;
 * the original filename is unknown. */
#include "Game/PlayerManage.h"
#include "Game/Player.h"
#include "Game/PlayerManager.h"
#include <vector>
#include "layout_check.h"

using Sonicteam::System::Geometry::Line;

s32 g_player1Id;

namespace Player {

PlayerManageUnit::PlayerManageUnit(const boost::shared_ptr<Player> &player) : m_player(player) {}

PlayerManageUnit::~PlayerManageUnit() {
    m_player->fn_80078B54();
}

} // namespace Player

PlayerManager::PlayerManager() {
    m_units.reserve(4);
}

PlayerManager::~PlayerManager() {}

void PlayerManager::Register(const boost::shared_ptr<Player::Player> &player) {
    int id = -1;
    bool found;
    do {
        found = false;
        ++id;
        for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
            boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
            if (unit->m_player->field_0x298 == id) {
                found = true;
                break;
            }
        }
    } while (found);

    fn_80077294(player.get(), id);
    m_units.push_back(
        boost::shared_ptr<Player::PlayerManageUnit>(new Player::PlayerManageUnit(player)));
}

void PlayerManager::Unregister(const boost::shared_ptr<Player::Player> &player) {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->m_player == player) {
            m_units.erase(it);
            return;
        }
    }
}

void PlayerManager::ShowPlayers() {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->m_player->fn_80073AA8();
    }
}

void PlayerManager::HidePlayers() {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->m_player->fn_80073A80();
    }
}

void PlayerManager::EndAwake() {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->m_player->fn_800794C8();
    }
}

void PlayerManager::StopChaosControl() {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        (*it)->m_player->fn_80079404();
    }
}

boost::weak_ptr<CharInfo> PlayerManager::GetPlayerByUser(s32 user) {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->m_player->field_0x54 == user) {
            return unit->m_player;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

boost::weak_ptr<CharInfo> PlayerManager::GetPlayer(s32 id) {
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (unit->m_player->field_0x298 == id) {
            return unit->m_player;
        }
    }
    return boost::weak_ptr<CharInfo>();
}

boost::weak_ptr<CharInfo> PlayerManager::GetNearestPlayer(const Vector3 *position) {
    boost::shared_ptr<CharInfo> nearest;
    float nearest_distance;
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (nearest.get() != 0) {
            float distance = DistanceSquared(*position, unit->m_player->m_position);
            if (nearest_distance > distance) {
                nearest = unit->m_player;
                nearest_distance = distance;
            }
        } else {
            nearest = unit->m_player;
            nearest_distance = DistanceSquared(*position, unit->m_player->m_position);
        }
    }
    return nearest;
}

boost::weak_ptr<CharInfo> PlayerManager::GetNearestPlayer(const Line &segment) {
    boost::shared_ptr<CharInfo> nearest;
    float nearest_distance;
    for (PlayerManager::UnitList::iterator it = m_units.begin(); it != m_units.end(); ++it) {
        boost::shared_ptr<Player::PlayerManageUnit> unit(*it);
        if (nearest.get() != 0) {
            float distance = fn_8003C660(&unit->m_player->m_position, &segment, 0);
            if (nearest_distance > distance) {
                nearest = unit->m_player;
                nearest_distance = distance;
            }
        } else {
            nearest = unit->m_player;
            nearest_distance = fn_8003C660(&unit->m_player->m_position, &segment, 0);
        }
    }
    return nearest;
}

s32 g_player2Id = 1;
