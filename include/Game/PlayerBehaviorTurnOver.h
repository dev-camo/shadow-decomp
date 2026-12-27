#ifndef GAME_PLAYERBEHAVIORTURNOVER_H
#define GAME_PLAYERBEHAVIORTURNOVER_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsTurnOver (class name from RTTI): the arguments for TurnOver, 0x10
 * bytes. TurnOverCommand builds them. The constructor (0x8009B04C in USA (GUPE8P)) and the
 * destructor (0x8009AFDC) are defined in the class: their only copies are in the file of that
 * command. The member's name is inferred. */
class InitializeArgsTurnOver : public InitializeArgs {
  public:
    InitializeArgsTurnOver(const boost::weak_ptr<Target> &target)
        : InitializeArgs(Type::TurnOver), m_target(target) {}
    virtual ~InitializeArgsTurnOver() {}

    /* 0x08 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(InitializeArgsTurnOver, 0x10);
CHECK_OFFSETOF(InitializeArgsTurnOver, m_target, 0x08);

/* Player::Behavior::TurnOver (class name from RTTI): the player takes hold of an object and turns
 * it over, 0x2C bytes. The names of its functions, members and enumerators are inferred. */
class TurnOver : public Behavior {
  public:
    enum Mode {
        MODE_START = 0, /* until the end of the motion in which the player takes hold */
        MODE_READY,     /* until FLAG_ACTION is set */
        MODE_TURN_OVER  /* its part of Update never runs, because FLAG_USED is tested first */
    };
    enum Flag {
        FLAG_GRAB = 0, /* the hands have hold (motion event 0x5000 with the value 1); not used */
        FLAG_USED,     /* the object has got the UseCommand */
        FLAG_CANCEL,   /* never set; the player would let go of the object */
        FLAG_ACTION,   /* the command to turn the object over has come in */
        FLAG_FINISHED  /* Update requests Idle */
    };

    TurnOver(const boost::shared_ptr<PlayerBase> &player);
    virtual ~TurnOver();
    /* args: InitializeArgsTurnOver. False when the target or its character info does not exist any
     * more. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsTurnOver. Plays STATE_TURN_OVER (blend 5.0f) and sends the object a
     * ReadyCommand. The player has the ability Jump. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also sends the object a CancelCommand when it has not been turned over. */
    virtual void Finalize(Type::Id nextId);
    /* StartActionCommand (0x106) and ApproachControlCommand (0x11C) set FLAG_ACTION. From then on
     * StartJumpCommand (0x104) is marked as received, so that it has no effect. */
    virtual void OnCommand(CharCommand *command);
    /* In MODE_READY, sends the object a UseCommand once FLAG_ACTION is set and lets the motion go
     * on with the turn (motion parameter 1.0f). Requests Idle at the end of that motion, and before
     * the turn also when the object does not exist any more. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: sets FLAG_GRAB. */
    void OnMotionEvent(MotionEventArgs &event);
    /* Send the object a command: it is lifted, turned over or put back (see
     * TurnOver::TurnOverTask). SendUseCommand also sets FLAG_USED. */
    void SendReadyCommand();
    void SendUseCommand();
    void SendCancelCommand();

    /* 0x1C */ boost::weak_ptr<CharInfo> m_targetInfo; /* the object */
    /* 0x24 */ BitSet32 m_flags;                       /* Flag */
    /* 0x28 */ int m_mode;                             /* Mode */
};
CHECK_SIZEOF(TurnOver, 0x2C);

extern const BehaviorDesc g_turnOverBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
