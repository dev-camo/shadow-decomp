#ifndef GAME_PLAYER_PLAYERBEHAVIORJUMPDASH_H
#define GAME_PLAYER_PLAYERBEHAVIORJUMPDASH_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::JumpDash (class name from RTTI): the player dashes forward in the air, which it
 * does instead of a homing attack when it has no target, 0x28 bytes. The names of its functions,
 * members and enumerators are inferred. */
class JumpDash : public Behavior {
  public:
    enum Mode {
        MODE_START = 0,  /* pushes the player forward */
        MODE_ACCELERATE, /* until m_accelTimer has run out */
        MODE_GLIDE       /* not reached, because the dash ends first */
    };

    JumpDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~JumpDash();
    /* True when the player has the ability HomingAttack and its character can dash (hasJumpDash in
     * g_characterTable). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_JUMP_DASH (blend 5.0f) and starts a belt (Effect::StartBelt, width 5.0f) and the
     * attack KIND_DASH. With the status bit SuperFlight the player turns to the input at once and
     * plays STATE_SUPER_JUMP_DASH, and there is neither gravity nor OnCollision. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Moves the player, which the input can steer. Requests Fall after 0.4 seconds, and Landing on
     * the ground. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_collisionEventHandler: requests WallHang for a wall that the player can hang
     * on (g_wallHangAttribute without g_noWallHangAttribute), and Fall for anything else and when
     * WallHang refuses. */
    void OnCollision(CollisionEventArgs &event);

    /* 0x1C */ int m_mode;         /* Mode */
    /* 0x20 */ float m_timer;      /* seconds until the dash ends, from 0.4 */
    /* 0x24 */ float m_accelTimer; /* seconds until the acceleration ends, from 2 */
};
CHECK_SIZEOF(JumpDash, 0x28);

extern const BehaviorDesc g_jumpDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
