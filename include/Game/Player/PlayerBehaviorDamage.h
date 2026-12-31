#ifndef GAME_PLAYER_PLAYERBEHAVIORDAMAGE_H
#define GAME_PLAYER_PLAYERBEHAVIORDAMAGE_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Damage (class name from RTTI): the player is hit and flies back, 0x28 bytes.
 * The names of its functions, members and enumerators are inferred. */
class Damage : public Behavior {
  public:
    enum Mode {
        MODE_START = 0,
        MODE_KNOCKED_BACK, /* until the end of the motion */
        MODE_RECOVER
    };

    Damage(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Damage();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsDamage. The player drops what it holds, turns towards the place that the
     * hit came from, unless the direction in args is zero, and flies back. In a super flight (the
     * status bit SuperFlight) it plays STATE_SUPER_DAMAGE. Otherwise it plays STATE_DAMAGE, also
     * flies up and loses up to ten rings (ScatterRings). Both motions have the blend 5.0f. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* The player stays invincible for two more seconds. */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode. In MODE_KNOCKED_BACK requests Fall when the player is still in the air after
     * 1.5 seconds, except in a super flight. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_RECOVER. In a super flight requests Super. Otherwise the player stays invincible and
     * jumps up with STATE_SPIN (blend 15.0f). The velocity of the ground that moves it is added
     * (GetRideVelocity), unless that points against its own. When it falls or is on the ground,
     * requests Fall. dt is not read; the North American Xbox release passes it all the same
     * (0x6CB10). */
    void UpdateRecovery(float dt);

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ int m_step;    /* of UpdateRecovery: 0 jumps, 1 waits, 2 has requested Fall */
    /* 0x24 */ float m_timer; /* seconds since Initialize */
};
CHECK_SIZEOF(Damage, 0x28);

extern const BehaviorDesc g_damageBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
