/* Full definitions of Player::PlayerManageUnit and UnkManager_80074194, included by
 * Game/PlayerManage.cpp and Game/Npc.cpp (kept separate from Game/PlayerManage.h so callers that
 * only pass UnkManager_80074194 * do not pull in <vector>). */
#ifndef GAME_UNKMANAGER_80074194_H
#define GAME_UNKMANAGER_80074194_H

#include "Game/PlayerManage.h"
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

namespace Player {

class Player;

/* Player::PlayerManageUnit (class name from RTTI). Holds one registered Player; its destructor
 * calls fn_80078B54 on that player. */
class PlayerManageUnit {
  public:
    explicit PlayerManageUnit(const boost::shared_ptr<Player> &player);
    ~PlayerManageUnit();

    /* 0x0 */ boost::shared_ptr<Player> field_0x0;
};
CHECK_SIZEOF(PlayerManageUnit, 0x8);

} // namespace Player

/* The player manager (placeholder name after its accessor, USA (GUPE8P) 0x80074194; the class has
 * no RTTI). Its constructor reserves four list entries. The list holds PlayerManageUnit objects
 * through shared pointers. */
class UnkManager_80074194 : public Sonicteam::System::Singleton<UnkManager_80074194> {
  public:
    typedef std::vector<boost::shared_ptr<Player::PlayerManageUnit> > UnitList;

    UnkManager_80074194();
    ~UnkManager_80074194();

    /* 0x0 */ UnitList field_0x0;
};
CHECK_SIZEOF(UnkManager_80074194, 0xC);

#endif
