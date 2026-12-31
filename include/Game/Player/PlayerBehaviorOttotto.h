#ifndef GAME_PLAYER_PLAYERBEHAVIOROTTOTTO_H
#define GAME_PLAYER_PLAYERBEHAVIOROTTOTTO_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Ottotto (class name from RTTI): the player sways at the edge of a cliff, 0x20
 * bytes. "Ottotto" is what one says in Japanese when one almost loses one's balance. The names of
 * its functions and members are inferred. */
class Ottotto : public Behavior {
  public:
    Ottotto(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ottotto();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_OTTOTTO (blend 0.0f). The status bit OnGround is set again, because Ground has
     * put the player back on the edge. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Plays sound 0x15 in the first frame. Requests Idle at the end of the motion. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_mode; /* 0 in the first frame, then 1 */
};
CHECK_SIZEOF(Ottotto, 0x20);

extern const BehaviorDesc g_ottottoBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
