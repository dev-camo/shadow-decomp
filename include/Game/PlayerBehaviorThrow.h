#ifndef GAME_PLAYERBEHAVIORTHROW_H
#define GAME_PLAYERBEHAVIORTHROW_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class PickupCharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsThrow (class name from RTTI at 0x804B0E40 in USA (GUPE8P), with
 * Player::Behavior::InitializeArgs as its only base): the arguments for Throw (id 0xA), 0x10
 * bytes. Holds a weak_ptr to the PickupCharInfo to throw at 0x8. Member name is inferred. */
class InitializeArgsThrow : public InitializeArgs {
  public:
    InitializeArgsThrow(const boost::weak_ptr<PickupCharInfo> &target)
        : InitializeArgs(0xA), m_target(target) {}
    virtual ~InitializeArgsThrow() {}

    /* 0x08 */ boost::weak_ptr<PickupCharInfo> m_target;
};
CHECK_SIZEOF(InitializeArgsThrow, 0x10);
CHECK_OFFSETOF(InitializeArgsThrow, m_target, 0x08);

/* Player::Behavior::Throw (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player throw behaviour with id 0xA (0x24 bytes). Parameter, helper and private member names
 * are inferred. */
class Throw : public Behavior {
  public:
    /* Leaves m_state uninitialized; Initialize() must run before Update(). */
    Throw(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Throw();
    /* dynamic_casts args to const InitializeArgsThrow & (throws std::bad_cast on mismatch). Returns
     * false when both throwArgs.m_target and m_player->GetHeldObject() have expired; true
     * otherwise. m_player must be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Throw: dynamic_casts args to const InitializeArgsThrow & (throws std::bad_cast on
     * mismatch); if throwArgs.m_target has not expired, passes it to m_player->SetHeldObject().
     * Calls m_player->StartIgnoreInput(), requests motion state 0x18 with argument 0.0f via
     * m_player->m_motion->fn_8006CB7C, installs fn_8008FA9C bound to a raw this pointer as
     * m_player->m_motionEventHandler (fn_802EB454() must clear it before Throw is destroyed),
     * clears the status bit PickupFinished, resets m_state to 0 and clears m_flags. m_player and
     * m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Throw: calls m_player->ClearHeldObject(), clears m_player->m_motionEventHandler and
     * calls m_player->EndIgnoreInput(). m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* When m_state == 0 and m_flags bit 0 is set, calls fn_800B7BCC(m_player) and increments
     * m_state. When fn_800A9E1C(m_player) succeeds, calls fn_800B7BCC(m_player) and requests
     * behaviour 0 via m_player->m_executer->fn_800A7F14 (the executer can decline). m_player,
     * m_player->m_executer (when fn_800A9E1C succeeds), and m_player->m_sound (inside fn_800B7BCC
     * when a held PickupCharInfo is present) must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a Throw for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 0 when
     * event.field_0x0 is 0x5000 and *static_cast<const int *>(event.field_0x4) == 3
     * (event.field_0x4 must be non-null when field_0x0 == 0x5000, unchecked). */
    void fn_8008FA9C(MotionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ UnkBitFlagWord<u32> m_flags;
};
CHECK_SIZEOF(Throw, 0x24);

} // namespace Behavior
} // namespace Player

/* Throw's behaviour record (placeholder name, USA (GUPE8P) address 0x804B0F44). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0F44;

#endif
