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

/* Player::Behavior::InitializeArgsTurnOver (class name from RTTI at 0x804B0FAC in USA (GUPE8P),
 * with Player::Behavior::InitializeArgs as its only base): the arguments for TurnOver (id 0xB),
 * 0x10 bytes. Holds a weak_ptr to the Target to turn over at 0x8. Constructor and destructor are
 * kept out of line in the unit of USA (GUPE8P) 0x8009AF40 (0x8009B04C and 0x8009AFDC, inferred
 * from that caller). Member name is inferred. */
class InitializeArgsTurnOver : public InitializeArgs {
  public:
    InitializeArgsTurnOver(const boost::weak_ptr<Target> &target)
        : InitializeArgs(0xB), m_target(target) {}
    virtual ~InitializeArgsTurnOver() {}

    /* 0x08 */ boost::weak_ptr<Target> m_target;
};
CHECK_SIZEOF(InitializeArgsTurnOver, 0x10);
CHECK_OFFSETOF(InitializeArgsTurnOver, m_target, 0x08);

/* Player::Behavior::TurnOver (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player turn-over behaviour with id 0xB (0x2C bytes). Parameter, helper and private member
 * names are inferred. */
class TurnOver : public Behavior {
  public:
    /* Leaves m_state uninitialized; fn_802EB4B8() must run before Update(). */
    TurnOver(const boost::shared_ptr<PlayerBase> &player);
    virtual ~TurnOver();
    /* dynamic_casts args to const InitializeArgsTurnOver & (throws std::bad_cast on mismatch).
     * Returns false when turnArgs.m_target has expired or its locked Target's m_info has expired
     * (m_target.lock() must be non-null when !expired(), unchecked); true otherwise. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters TurnOver: dynamic_casts args to const InitializeArgsTurnOver & (throws std::bad_cast
     * on mismatch), sets m_player->field_0xA0 bit 1, requests motion state 0x1C with argument
     * 5.0f via m_player->field_0x230->fn_8006CB7C, installs fn_80090698 bound to a raw this
     * pointer as m_player->field_0x74 (fn_802EB454() must clear it before TurnOver is destroyed),
     * locks turnArgs.m_target and stores its m_info.lock() into m_targetInfo (both
     * turnArgs.m_target.lock() and m_player->field_0x230 must be non-null, unchecked), calls
     * fn_800905D0() to send ReadyCommand, clears m_flags and resets m_state to 0. m_player must
     * be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits TurnOver: resets m_player->field_0xA0 bit 1, clears m_player->field_0x74, calls
     * fn_800903D8() to send CancelCommand if m_flags bit 1 is not set, and resets m_targetInfo.
     * m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands:
     * - 0x104: if m_flags bit 3 is set, marks the command as received.
     * - 0x106 / 0x11C: sets m_flags bit 3 and marks the command as received.
     * command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* If m_flags bit 1 is set, sets m_flags bit 4 when fn_800A9E1C(m_player) succeeds. Otherwise
     * sets m_flags bit 4 if m_targetInfo has expired; else locks m_targetInfo and dispatches on
     * m_state (0: advances m_state when fn_800A9E1C succeeds; 1: when m_flags bit 3 is set, calls
     * fn_800904FC(), calls m_player->field_0x230->fn_800AA7B8(1.0f) and advances m_state; 2: sets
     * m_flags bit 4 when fn_800A9E1C succeeds), and if m_flags bit 2 is set calls fn_800903D8()
     * and sets m_flags bit 4. Finally, if m_flags bit 4 is set, requests behaviour 0 via
     * m_player->field_0x22C->fn_800A7F14 (the executer can decline). m_player,
     * m_player->field_0x230 (state 1 with flag 3) and m_player->field_0x22C (flag 4) must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a TurnOver for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->field_0x74: sets m_flags bit 0 when event.field_0x0
     * is 0x5000 and *static_cast<const int *>(event.field_0x4) == 1 (event.field_0x4 must be
     * non-null when field_0x0 == 0x5000, unchecked). */
    void fn_80090698(MotionEventArgs &event);
    /* Locks m_targetInfo and, if live, sends it a new ReadyCommand(m_player->field_0x260). */
    void fn_800905D0();
    /* Locks m_targetInfo, sends it a new UseCommand(m_player->field_0x260) if live, and sets
     * m_flags bit 1. */
    void fn_800904FC();
    /* Locks m_targetInfo and, if live, sends it a new CancelCommand(m_player->field_0x260). */
    void fn_800903D8();

    /* 0x1C */ boost::weak_ptr<CharInfo> m_targetInfo;
    /* 0x24 */ UnkBitFlagWord<u32> m_flags;
    /* 0x28 */ int m_state;
};
CHECK_SIZEOF(TurnOver, 0x2C);

} // namespace Behavior
} // namespace Player

/* TurnOver's behaviour record (placeholder name, USA (GUPE8P) address 0x804B10B8). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B10B8;

#endif
