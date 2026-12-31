#ifndef GAME_PLAYER_NPC_PLAYERBEHAVIORHIDE_H
#define GAME_PLAYER_NPC_PLAYERBEHAVIORHIDE_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Hide (class name from RTTI): an NPC is hidden and does not collide with
 * anything, 0x1C bytes. */
class Hide : public Behavior {
  public:
    Hide(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Hide();
    /* False after Hide itself. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Empty. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;
};
CHECK_SIZEOF(Hide, 0x1C);

extern const BehaviorDesc g_hideBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
