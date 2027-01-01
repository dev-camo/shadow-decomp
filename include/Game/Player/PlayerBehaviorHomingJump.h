#ifndef GAME_PLAYER_PLAYERBEHAVIORHOMINGJUMP_H
#define GAME_PLAYER_PLAYERBEHAVIORHOMINGJUMP_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsHomingJump (class name from RTTI): the arguments for HomingJump,
 * 0x18 bytes. With the zero vector as the direction the player jumps against the gravity. The
 * constructor (0x800857B0 in USA (GUPE8P)) and the destructor (0x80085754) are defined in the class
 * (inferred): their only copies are among the code of PlayerBehaviorHomingAttack.cpp, the first
 * file in the link that uses them. The names of the members are inferred. */
class InitializeArgsHomingJump : public InitializeArgs {
  public:
    InitializeArgsHomingJump(const Vector3 &direction, bool isHighJump)
        : InitializeArgs(Type::HomingJump), m_direction(direction), m_isHighJump(isHighJump) {}
    virtual ~InitializeArgsHomingJump() {}

    /* 0x08 */ Vector3 m_direction;
    /* 0x14 */ bool m_isHighJump;
};
CHECK_SIZEOF_GC(InitializeArgsHomingJump, 0x18);

/* Player::Behavior::HomingJump (class name from RTTI): the player rebounds from what it hit with
 * the homing attack, 0x30 bytes. The names of its members and enumerators are inferred. */
class HomingJump : public Behavior {
  public:
    enum Mode {
        MODE_ACCELERATE = 0, /* for 0.75 seconds */
        MODE_RISE
    };

    HomingJump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~HomingJump();
    /* False during another HomingJump. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Throws the player along the direction of args, with 150 units a second or 200 for a high
     * jump, plays STATE_HOMING_JUMP (blend 2.0f), starts the attack KIND_JUMP and lets the user's
     * pad vibrate. args of another class make the cast throw std::bad_cast. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Requests Fall when the player falls, and Landing on the ground. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_mode;      /* Mode */
    /* 0x20 */ float m_timer;   /* seconds until the acceleration ends */
    /* 0x24 */ Vector3 m_accel; /* the acceleration by the rebound */
};
CHECK_SIZEOF_GC(HomingJump, 0x30);
CHECK_SIZEOF_PS2(HomingJump, 0x40);

extern const BehaviorDesc g_homingJumpBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
