#ifndef GAME_PLAYER_PLAYERBEHAVIORTHROW_H
#define GAME_PLAYER_PLAYERBEHAVIORTHROW_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class PickupCharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsThrow (class name from RTTI): the arguments for Throw, 0x10
 * bytes. ThrowCommand builds them. The constructor (0x8009B1AC in USA (GUPE8P)) and the destructor
 * (0x8009B13C) are defined in the class: their only copies are in the file of that command. The
 * member's name is inferred. */
class InitializeArgsThrow : public InitializeArgs {
  public:
    InitializeArgsThrow(const boost::weak_ptr<PickupCharInfo> &object)
        : InitializeArgs(Type::Throw), m_object(object) {}
    virtual ~InitializeArgsThrow() {}

    /* 0x08 */ boost::weak_ptr<PickupCharInfo> m_object; /* empty: the one that the player holds */
};
CHECK_SIZEOF(InitializeArgsThrow, 0x10);
CHECK_OFFSETOF(InitializeArgsThrow, m_object, 0x08);

/* Player::Behavior::Throw (class name from RTTI): the player throws the object that it holds, 0x24
 * bytes. The names of its functions, members and enumerators are inferred. */
class Throw : public Behavior {
  public:
    enum Mode { MODE_START = 0, MODE_THROWN };
    enum Flag {
        FLAG_RELEASE_OBJECT = 0 /* the hands let go (MOTION_ATTRIBUTE_RELEASE_OBJECT) */
    };

    Throw(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Throw();
    /* args: InitializeArgsThrow. False when there is no object in it and the player holds none. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsThrow. The player takes the object in it, if there is one, and plays
     * STATE_THROW (blend 0.0f). Its input is ignored until Finalize. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also empties the player's hands (ClearHeldObject). */
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Throws the object (ThrowHeldObject) when FLAG_RELEASE_OBJECT is set, at the latest at the end
     * of the motion, and then requests Idle. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: sets FLAG_RELEASE_OBJECT. */
    void OnMotionEvent(MotionEventArgs &event);

    /* 0x1C */ int m_mode;       /* Mode */
    /* 0x20 */ BitSet32 m_flags; /* Flag */
};
CHECK_SIZEOF(Throw, 0x24);

extern const BehaviorDesc g_throwBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
