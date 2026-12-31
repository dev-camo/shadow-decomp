#ifndef GAME_PLAYER_PLAYERSHADOWBEHAVIOR_H
#define GAME_PLAYER_PLAYERSHADOWBEHAVIOR_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Player::Shadow::ShadowBehavior (class name from RTTI): makes Shadow's behaviours from the table
 * of descriptors in PlayerShadowBehavior.cpp. The constructor calls onFactoryCreate of each
 * descriptor that has one, the destructor onFactoryDestroy. */
class ShadowBehavior : public Behavior::Factory {
  public:
    ShadowBehavior(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowBehavior();
    /* Returns a new behaviour, or an empty pointer when the table has no descriptor for id (which
     * is used as the index without a check). While the status bit SuperFlight is set, Super takes
     * the place of Idle, Fall and Landing. */
    virtual boost::shared_ptr<Behavior::Behavior> Create(Behavior::Type::Id id);

    /* 0x4 */ boost::shared_ptr<PlayerBase> m_player; /* name inferred */
};
CHECK_SIZEOF(ShadowBehavior, 0xC);

/* Returns a new ShadowBehavior for player (name inferred). */
boost::shared_ptr<Behavior::Factory>
CreateBehaviorFactory(const boost::shared_ptr<PlayerBase> &player);

} // namespace Shadow
} // namespace Player

#endif
