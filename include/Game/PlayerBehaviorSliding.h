#ifndef GAME_PLAYERBEHAVIORSLIDING_H
#define GAME_PLAYERBEHAVIORSLIDING_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Sliding (class name from RTTI): the player slides along the ground, also where
 * it is too low to stand, 0x28 bytes. The names of its functions, members and enumerators are
 * inferred. */
class Sliding : public Behavior {
  public:
    enum Mode {
        MODE_SLIDE = 0,
        MODE_STAND_UP /* until the player's collision sphere has its size back */
    };

    Sliding(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Sliding();
    /* True unless the player slides already. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_SLIDING (blend 10.0f, motion parameter 1.0f) and sound 9, and starts the
     * attack. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also gives the collision sphere its size back and ends the attack. */
    virtual void Finalize(Type::Id nextId);
    /* - StartJumpCommand (0x104): requests Jump, up and backwards, if the player can stand up.
     * - ChaosBlastCommand (0x113): is refused with sound 0 if the player cannot stand up. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode. The player has the ability Jump only on the ground. Requests Ground, or Fall
     * in the air, when the player moves more along the ground's normal than along the ground; that
     * can replace what UpdateStandUp has requested in the same frame. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_SLIDE: makes the collision sphere small and lets the input turn the player and its
     * velocity. When the motion has ended and the player has less than 150 units a second, it
     * stands up; where it cannot, it slides on at that speed. */
    void UpdateSlide(float dt);
    /* MODE_STAND_UP: gives the collision sphere its size back, then requests Ground. */
    void UpdateStandUp(float dt);
    /* Starts the attack KIND_SLIDING and a belt (Effect::StartBelt), and sets the status bit
     * BehaviorAttack. */
    void StartAttack();
    void StopAttack();
    /* Brings the radius of the collision sphere one step closer to s_minRadius (lower), or to
     * m_savedRadius. Returns whether it has reached it. */
    bool StepRadius(bool lower);
    /* Returns whether the player has room above it for its full height. */
    bool CanStandUp();

    /* 0x1C */ float m_savedRadius; /* the radius of the collision sphere before the slide */
    /* 0x20 */ int m_mode;          /* Mode */
    /* 0x24 */ int m_endedFrames;   /* frames since the end of the motion */
};
CHECK_SIZEOF(Sliding, 0x28);

extern const BehaviorDesc g_slidingBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
