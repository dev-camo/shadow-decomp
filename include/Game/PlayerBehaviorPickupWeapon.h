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
 * with Player::Behavior::InitializeArgs as its only base): the arguments for PickupWeapon (id
 * 0x16). Only m_target at 0x8 (empty when dropping the current weapon) is read here; no
 * constructor, destructor or allocation of this class has been located, so the full extent is
 * unknown. Member name is inferred. */
class InitializeArgsPickupWeapon : public InitializeArgs {
  public:
    InitializeArgsPickupWeapon() : InitializeArgs(0x16) {}
    /* Takes target by value: PickupWeaponCommand::fn_801D9CFC (USA (GUPE8P) 0x8009B9CC) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009BBDC. */
    InitializeArgsPickupWeapon(boost::weak_ptr<CharInfo> target)
        : InitializeArgs(0x16), m_target(target) {}
    virtual ~InitializeArgsPickupWeapon() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_target;
};
CHECK_SIZEOF(InitializeArgsPickupWeapon, 0x10);
CHECK_OFFSETOF(InitializeArgsPickupWeapon, m_target, 0x08);

/* Player::Behavior::PickupWeapon (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player weapon-pickup/drop behaviour with id 0x16 (0x2C bytes). Parameter, helper and
 * private member names are inferred. */
class PickupWeapon : public Behavior {
  public:
    /* Leaves m_state and m_eventFired uninitialized; Initialize() must run before Update(). */
    PickupWeapon(const boost::shared_ptr<PlayerBase> &player);
    virtual ~PickupWeapon();
    /* dynamic_casts &args to const InitializeArgsPickupWeapon * (args must be an
     * InitializeArgsPickupWeapon; unchecked for null). Returns false when previousId == 0x16, or
     * when pickupArgs->m_target has expired and m_player->m_weapon->UnkSlot5() == 0; true
     * otherwise. m_player and (when pickupArgs->m_target has expired) m_player->m_weapon must be
     * non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters PickupWeapon: dynamic_casts &args to const InitializeArgsPickupWeapon * (args must be
     * an InitializeArgsPickupWeapon; unchecked for null). When pickupArgs->m_target has expired,
     * plays motion 0x1B (blend 0.0f), calls m_player->m_motion->fn_800AA6C0(false), sets m_state =
     * 1, and resets m_target. Otherwise plays motion 0x1A (blend 0.0f), also calls
     * fn_800AA6C0(false) and m_player->m_weapon->UnkSlot11() when the status bit HasWeapon is set,
     * sets m_state = 0, and assigns m_target = pickupArgs->m_target. Installs fn_8008CCF4 bound to
     * a raw this pointer as m_player->m_motionEventHandler (fn_802EB454() must clear it before
     * PickupWeapon is destroyed), clears m_eventFired, and zeroes m_player->field_0x18 via
     * Vector3::Clear. m_player, m_player->m_motion, and (when pickupArgs->m_target is live and the
     * status bit HasWeapon is set) m_player->m_weapon must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits PickupWeapon: clears m_player->m_motionEventHandler. m_player must be non-null
     * (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* When m_eventFired is set, dispatches on m_state (0: locks m_target and, only when live,
     * allocates a UseCommand(m_player->m_self) and transfers ownership to target->ReceiveCommand,
     * then sets m_state = 4; 1: calls m_player->m_weapon->UnkSlot11() and sets m_state = 4; 2:
     * calls UnkSlot11() and sets m_state = 3; nothing in this file sets m_state to 2) and clears
     * m_eventFired. Always runs m_player->UpdatePosition() and fn_8009728C(m_player, 0), and when
     * fn_800A9E1C(m_player) succeeds, plays motion 0x1A (blend 0.0f) and sets m_state = 0 in state
     * 3, or requests behaviour 0 via m_player->m_executer->fn_800A7F14 in state 4 (the executer may
     * decline). m_player and any sub-task dereferenced in the active state must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a PickupWeapon for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_eventFired = true when
     * event.field_0x0 == 0x5000. */
    void fn_8008CCF4(MotionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ bool m_eventFired;
    /* 0x24 */ boost::weak_ptr<CharInfo> m_target;
};
CHECK_SIZEOF(PickupWeapon, 0x2C);

} // namespace Behavior
} // namespace Player

/* PickupWeapon's behaviour record (placeholder name, USA (GUPE8P) address 0x804B0C90). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0C90;

#endif
