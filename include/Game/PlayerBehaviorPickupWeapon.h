#ifndef GAME_PLAYERBEHAVIORPICKUPWEAPON_H
#define GAME_PLAYERBEHAVIORPICKUPWEAPON_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsPickupWeapon (class name from RTTI at USA (GUPE8P) 0x804B0B78,
 * with Player::Behavior::InitializeArgs as its only base): the arguments for PickupWeapon. Only
 * m_item at 0x8 (empty when dropping the current weapon) is read here; no constructor, destructor
 * or allocation of this class has been located, so the full extent is unknown. Member name is
 * inferred. */
class InitializeArgsPickupWeapon : public InitializeArgs {
  public:
    InitializeArgsPickupWeapon() : InitializeArgs(Type::PickupWeapon) {}
    /* Takes target by value: PickupWeaponCommand::fn_801D9CFC (USA (GUPE8P) 0x8009B9CC) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009BBDC. */
    InitializeArgsPickupWeapon(boost::weak_ptr<CharInfo> target)
        : InitializeArgs(Type::PickupWeapon), m_item(target) {}
    virtual ~InitializeArgsPickupWeapon() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_item;
};
CHECK_SIZEOF(InitializeArgsPickupWeapon, 0x10);
CHECK_OFFSETOF(InitializeArgsPickupWeapon, m_item, 0x08);

/* Player::Behavior::PickupWeapon (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player weapon-pickup/drop behaviour (0x2C bytes). m_item has its name from the debug
 * display of the E3 2005 prototype (G9SJ8P, 0x800A8708), which prints "Item Expire" when the object
 * does not exist any more; the other names are inferred. */
class PickupWeapon : public Behavior {
  public:
    /* Leaves m_mode and m_eventFired uninitialized; Initialize() must run before Update(). */
    PickupWeapon(const boost::shared_ptr<PlayerBase> &player);
    virtual ~PickupWeapon();
    /* dynamic_casts &args to const InitializeArgsPickupWeapon * (args must be an
     * InitializeArgsPickupWeapon; unchecked for null). Returns false when previousId ==
     * Type::PickupWeapon, or when pickupArgs->m_item has expired and
     * m_player->m_weapon->UnkSlot5() == 0; true otherwise. m_player and (when pickupArgs->m_item
     * has expired) m_player->m_weapon must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters PickupWeapon: dynamic_casts &args to const InitializeArgsPickupWeapon * (args must be
     * an InitializeArgsPickupWeapon; unchecked for null). When pickupArgs->m_item has expired,
     * plays STATE_CAST_WEAPON (blend 0.0f), calls m_player->m_motion->SetAiming(false), sets
     * m_mode = 1, and resets m_item. Otherwise plays STATE_PICKUP_WEAPON (blend 0.0f), also
     * calls SetAiming(false) and m_player->m_weapon->UnkSlot11() when the status bit HasWeapon is
     * set, sets m_mode = 0, and assigns m_item = pickupArgs->m_item. Installs fn_8008CCF4
     * bound to a raw this pointer as m_player->m_motionEventHandler (Finalize() must clear it
     * before PickupWeapon is destroyed), clears m_eventFired, and zeroes m_player->field_0x18 via
     * Vector3::Clear. m_player, m_player->m_motion, and (when pickupArgs->m_item is live and the
     * status bit HasWeapon is set) m_player->m_weapon must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits PickupWeapon: clears m_player->m_motionEventHandler. m_player must be non-null
     * (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* When m_eventFired is set, dispatches on m_mode (0: locks m_item and, only when live,
     * allocates a UseCommand(m_player->m_self) and transfers ownership to target->ReceiveCommand,
     * then sets m_mode = 4; 1: calls m_player->m_weapon->UnkSlot11() and sets m_mode = 4; 2:
     * calls UnkSlot11() and sets m_mode = 3; nothing in this file sets m_mode to 2) and clears
     * m_eventFired. Always runs m_player->UpdatePosition() and MoveWithCollision(m_player, 0), and
     * when IsMotionEnd(m_player) succeeds, plays STATE_PICKUP_WEAPON (blend 0.0f) and sets m_mode
     * = 0 in state 3, or requests Idle via m_player->m_executer->ChangeBehavior in state 4 (the
     * executer may decline). m_player and any sub-task dereferenced in the active state must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a PickupWeapon for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_eventFired = true when
     * event.eventId == 0x5000. */
    void fn_8008CCF4(MotionEventArgs &event);

    /* 0x1C */ int m_mode;
    /* 0x20 */ bool m_eventFired;
    /* 0x24 */ boost::weak_ptr<CharInfo> m_item;
};
CHECK_SIZEOF(PickupWeapon, 0x2C);

extern const BehaviorDesc g_pickupWeaponBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
