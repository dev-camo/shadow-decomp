#ifndef GAME_PLAYER_PLAYERBEHAVIORIDLE_H
#define GAME_PLAYER_PLAYERBEHAVIORIDLE_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Idle (class name from RTTI): the player stands and waits, 0x20 bytes. The names
 * of its functions and members are inferred. */
class Idle : public Behavior {
  public:
    Idle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Idle();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_IDLE (blend 5.0f) and lets the head turn to the target (SetLookAtTarget). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* WaitTalkingCommand, which is sent now and then while the player waits (see
     * Executer::UpdateWaitTalking): the player makes the gesture that goes with a spoken line
     * (motion parameter -1.0f). Every fifth time, or later if it holds an object then, it makes
     * another one (-2.0f) and marks the command as received, and then it says nothing. */
    virtual void OnCommand(CharCommand *command);
    /* Does nothing until the status bit Loaded2 is set. The status bit StandStill is on while the
     * player stands still on the ground without input (see CanStandStill). Requests Fall in the
     * air, and Ground when there is input or the player has more than 5 units a second. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_waitTalkingCount; /* WaitTalkingCommands since the last silent gesture */
};
CHECK_SIZEOF(Idle, 0x20);

extern const BehaviorDesc g_idleBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
