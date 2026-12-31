#ifndef GAME_PLAYER_PLAYERBEHAVIORPICKUPWEAPON_H
#define GAME_PLAYER_PLAYERBEHAVIORPICKUPWEAPON_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsPickupWeapon (class name from RTTI): the arguments for
 * PickupWeapon, 0x10 bytes. PickupWeaponCommand and CastWeaponCommand build them. The constructors
 * (0x8009BBDC and 0x8009B978 in USA (GUPE8P)) and the destructor (0x8009B908) are defined in the
 * class: their only copies are in the file of these commands. */
class InitializeArgsPickupWeapon : public InitializeArgs {
  public:
    InitializeArgsPickupWeapon() : InitializeArgs(Type::PickupWeapon) {}
    /* item is passed by value: PickupWeaponCommand copies the weak pointer before the call
     * (0x8009B9CC). */
    InitializeArgsPickupWeapon(boost::weak_ptr<CharInfo> item)
        : InitializeArgs(Type::PickupWeapon), m_item(item) {}
    virtual ~InitializeArgsPickupWeapon() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_item; /* empty: the player drops its weapon */
};
CHECK_SIZEOF(InitializeArgsPickupWeapon, 0x10);
CHECK_OFFSETOF(InitializeArgsPickupWeapon, m_item, 0x08);

/* Player::Behavior::PickupWeapon (class name from RTTI): the player picks up a weapon or drops the
 * one that it has, 0x2C bytes. m_item has its name from the debug display of the E3 2005 prototype
 * (G9SJ8P, 0x800A8708), which prints "Item Expire" when the object does not exist any more; the
 * other names are inferred. */
class PickupWeapon : public Behavior {
  public:
    enum Mode {
        MODE_PICKUP = 0,
        MODE_CAST,        /* drops the weapon */
        MODE_CHANGE_CAST, /* never requested; as MODE_CAST, but MODE_PICKUP follows */
        MODE_CHANGE_END,  /* starts MODE_PICKUP at the end of the motion */
        MODE_END          /* requests Idle at the end of the motion */
    };

    PickupWeapon(const boost::shared_ptr<PlayerBase> &player);
    virtual ~PickupWeapon();
    /* args: InitializeArgsPickupWeapon. False after PickupWeapon itself, and when there is no
     * weapon in args and the player has none either. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsPickupWeapon. Stops the player and its aiming. With a weapon in args
     * plays STATE_PICKUP_WEAPON (blend 0.0f), and a weapon that the player has is dropped at once;
     * without one plays STATE_CAST_WEAPON (blend 0.0f). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* When the motion event has come, MODE_PICKUP sends the weapon a UseCommand and MODE_CAST drops
     * the player's weapon (Player::WeaponBase::CastWeapon). Both go on with MODE_END. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The player's m_motionEventHandler: MOTION_EVENT_ATTRIBUTE sets m_eventFired. */
    void OnMotionEvent(MotionEventArgs &event);

    /* 0x1C */ int m_mode;        /* Mode */
    /* 0x20 */ bool m_eventFired; /* the hand takes the weapon or lets go of it */
    /* 0x24 */ boost::weak_ptr<CharInfo> m_item;
};
CHECK_SIZEOF(PickupWeapon, 0x2C);

extern const BehaviorDesc g_pickupWeaponBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
