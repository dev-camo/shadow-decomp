#ifndef GAME_PLAYER_PLAYERBEHAVIORWALLJUMP_H
#define GAME_PLAYER_PLAYERBEHAVIORWALLJUMP_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::WallJump (class name from RTTI): the player jumps off a wall, 0x3C bytes. The
 * names of its functions and members are inferred. */
class WallJump : public Behavior {
  public:
    WallJump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~WallJump();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsWallJump. Plays STATE_WALL_JUMP (blend 10.0f). There are two jumps:
     * - With another wall to hang on in this direction (HasOppositeWall) the player flies there
     *   with 200 units a second, for at most 4 seconds. It has no gravity then and starts a belt
     *   (Effect::StartBelt, width 5.0f).
     * - Otherwise it jumps with 60 units a second and with gravity, for at most 0.75 seconds. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Accelerates the player in the direction of the jump. Requests Fall when the time is over, or
     * when the wall is not in the way any more during the flight, and Landing on the ground. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Returns whether there is a wall to hang on in the direction of the jump, up to 80 units away
     * from the wall with the normal wallNormal. */
    bool HasOppositeWall(const Vector3 &wallNormal, const Vector3 &direction);
    /* Returns whether the line from position to position + offset hits a wall to hang on (attribute
     * g_wallHangAttribute). */
    bool HitsHangWall(const Vector3 &position, const Vector3 &offset);
    /* The callback for the player's collisions, except those with a surface from which the player
     * moves away: requests WallHang when the player has reached a wall to hang on during the flight
     * without gravity, and otherwise Fall. */
    void OnCollision(CollisionEventArgs &event);

    /* 0x1C */ Vector3 m_jumpDir;
    /* 0x28 */ Vector3 m_prevVel; /* the velocity before the player was moved */
    /* 0x34 */ int field_0x34;    /* set to 0 and never read */
    /* 0x38 */ float m_timer;     /* seconds until the player falls */
};
CHECK_SIZEOF_GC(WallJump, 0x3C);
CHECK_SIZEOF_PS2(WallJump, 0x50);

extern const BehaviorDesc g_wallJumpBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
