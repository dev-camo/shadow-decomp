#ifndef GAME_PLAYER_PLAYERBEHAVIORLANDING_H
#define GAME_PLAYER_PLAYERBEHAVIORLANDING_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsGround (class name from RTTI): the arguments for Ground, 0xC
 * bytes. The constructor (0x80084504 in USA (GUPE8P)) and the destructor (0x800844A8) are defined
 * in the class (inferred): their only copies and the vtable are in PlayerBehaviorGroundAttack.cpp,
 * the first file in the link that uses them. */
class InitializeArgsGround : public InitializeArgs {
  public:
    InitializeArgsGround(bool startsAtMaxAccel)
        : InitializeArgs(Type::Ground), m_startsAtMaxAccel(startsAtMaxAccel) {}
    virtual ~InitializeArgsGround() {}

    /* The player accelerates with full strength from the start instead of according to its speed
     * (name inferred). Every caller passes false. */
    /* 0x8 */ bool m_startsAtMaxAccel;
};
CHECK_SIZEOF(InitializeArgsGround, 0xC);

/* Player::Behavior::Landing (class name from RTTI): the player lands after a fall or a jump, 0x24
 * bytes. The names of its members are inferred. */
class Landing : public Behavior {
  public:
    Landing(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Landing();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_LANDING (blend 5.0f). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Requests Idle when the motion ends. Once the player has reached the ground, it can jump and
     * attack again, and Ground is requested as soon as there is input, or after a tenth of a second
     * when the player is faster than 50 units a second. A player without input loses its velocity
     * when it reaches the ground. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ float m_timer; /* the rest of the tenth of a second (see Update) */
    /* 0x20 */ bool m_landed; /* the player has reached the ground */
};
CHECK_SIZEOF(Landing, 0x24);

extern const BehaviorDesc g_landingBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
