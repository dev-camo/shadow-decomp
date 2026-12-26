#ifndef GAME_PLAYERBEHAVIORPICKUPOBJECT_H
#define GAME_PLAYERBEHAVIORPICKUPOBJECT_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class PickupCharInfo;
class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsPickupObject (class name from RTTI): the arguments for
 * PickupObject, 0x10 bytes. PickupObjectCommand builds them. The constructor (0x8009B30C in USA
 * (GUPE8P)) and the destructor (0x8009B29C) are defined in the class: their only copies are in the
 * file of that command. The member's name is inferred. */
class InitializeArgsPickupObject : public InitializeArgs {
  public:
    InitializeArgsPickupObject(const boost::weak_ptr<Target> &target)
        : InitializeArgs(Type::PickupObject), m_target(target) {}
    virtual ~InitializeArgsPickupObject() {}

    /* 0x08 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(InitializeArgsPickupObject, 0x10);
CHECK_OFFSETOF(InitializeArgsPickupObject, m_target, 0x08);

/* Player::Behavior::PickupObject (class name from RTTI): the player picks up an object, 0x2C bytes.
 * m_mode has its name from the debug display of the E3 2005 prototype (G9SJ8P, 0x800A7260), which
 * labels it "Mode"; the other names are inferred. */
class PickupObject : public Behavior {
  public:
    enum Mode {
        MODE_REACH = 0,  /* until FLAG_GRAB is set */
        MODE_WAIT_READY, /* until FLAG_PICKED_UP is set */
        MODE_PICKED_UP
    };
    enum Flag {
        FLAG_GRAB = 0,  /* the hands reach the object (motion event 0x5000 with the value 1) */
        FLAG_PICKED_UP, /* the object has answered with a ReadyCommand */
        FLAG_CANCELLED, /* a CancelCommand has come in */
        FLAG_FINISHED   /* the motion is over, or the object does not exist any more */
    };

    PickupObject(const boost::shared_ptr<PlayerBase> &player);
    virtual ~PickupObject();
    /* args: InitializeArgsPickupObject. False when the target does not exist any more or does not
     * belong to a PickupCharInfo. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsPickupObject. Plays STATE_PICKUP_OBJECT (blend 5.0f). The player holds
     * the object from now on (SetHeldObject), and its input is ignored until Finalize. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also empties the player's hands when FLAG_PICKED_UP is not set. */
    virtual void Finalize(Type::Id nextId);
    /* ReadyCommand (0xE) sets FLAG_PICKED_UP, CancelCommand (0xF) sets FLAG_CANCELLED. */
    virtual void OnCommand(CharCommand *command);
    /* MODE_REACH sends the object a PickupCommand and plays the sound 0x16, MODE_WAIT_READY
     * requests a vibration of the pad (fn_8034DF48). The end of the motion sets the status bit
     * PickupFinished. Requests Idle when FLAG_CANCELLED or FLAG_FINISHED is set. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: sets FLAG_GRAB. */
    void OnMotionEvent(MotionEventArgs &event);

    /* 0x1C */ boost::weak_ptr<PickupCharInfo> m_object;
    /* 0x24 */ UnkBitFlags_80014E04 m_flags; /* Flag */
    /* 0x28 */ int m_mode;                   /* Mode */
};
CHECK_SIZEOF(PickupObject, 0x2C);

extern const BehaviorDesc g_pickupObjectBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
