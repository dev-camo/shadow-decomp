#ifndef GAME_PLAYERBEHAVIORHIDE_H
#define GAME_PLAYERBEHAVIORHIDE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Hide (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player/NPC hide behaviour. Parameter names are inferred. */
class Hide : public Behavior {
  public:
    Hide(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Hide();
    /* Returns true when previousId is not 0x23 (Hide's own id). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Sets the status bits Hidden and NoCollision (unchecked non-null m_player). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Clears the status bits Hidden and NoCollision (unchecked non-null m_player). */
    virtual void Finalize(Type::Id nextId);
    /* Empty override. */
    virtual void OnCommand(CharCommand *command);
    /* Empty override. */
    virtual void Update(float dt);

    /* Allocates a Hide for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;
};
CHECK_SIZEOF(Hide, 0x1C);

extern const BehaviorDesc g_hideBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
