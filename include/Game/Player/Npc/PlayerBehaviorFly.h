#ifndef GAME_PLAYER_NPC_PLAYERBEHAVIORFLY_H
#define GAME_PLAYER_NPC_PLAYERBEHAVIORFLY_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc

namespace Behavior {

/* Player::Behavior::Fly (class name from RTTI): an NPC flies, 0x24 bytes. Its id is Type::Idle,
 * because FlyTypeBehaviorFactory makes it in the place of Idle. The name of its member is
 * inferred. */
class Fly : public Behavior {
  public:
    Fly(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fly();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_IDLE (blend 5.0f). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Accelerates the NPC along its input vector. From 200 units a second on it turns into the
     * direction in which it flies, below that to the character that it follows. The parameter of
     * its motion grows from 0 to 3 with its speed. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc; /* the same character as m_player */
};
CHECK_SIZEOF(Fly, 0x24);

extern const BehaviorDesc g_flyBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
