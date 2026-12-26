#ifndef GAME_PLAYERBEHAVIORAIRATTACK_H
#define GAME_PLAYERBEHAVIORAIRATTACK_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::AirAttack (class name from RTTI at USA (GUPE8P) 0x804AF790, with
 * Player::Behavior::Behavior as its only base): player aerial attack behaviour (id 0x1A), 0x28
 * bytes. Member names and private helper signature are inferred from its implementation and vtable
 * (USA (GUPE8P) 0x805203C4). */
class AirAttack : public Behavior {
  public:
    /* Constructs AirAttack with name "AirAttack" and behaviour id 0x1A; leaves m_state, m_timer
     * and m_hasWeapon uninitialized, as the original does. Initialize sets m_state and
     * m_hasWeapon on every path before Update runs, and m_timer is set before every state that
     * reads it (state 2 in Initialize; state 5 in states 4 and 7). */
    explicit AirAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~AirAttack();
    /* Returns true when previousId != 0x1A. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Resets m_state = 0, sets the status bit AirAttack and the abilities Attack and UseWeapon,
     * dispatches on field_0x238->UnkSlot6() when the status bit HasWeapon is set (categories 1/2/6
     * -> motion 0x23, UnkSlot8, m_timer = 0.3f, m_state = 2; category 3 -> motion 0x23, UnkSlot8,
     * m_state = 3; category 5 -> motion 0x22; category 4 -> motion 0x23, UnkSlot8, m_state = 6;
     * sets m_hasWeapon = true; otherwise plays motion 0x21 and clears m_hasWeapon), and calls
     * fn_800A2D08 with field_0x23C. m_player, field_0x230, field_0x23C and (when the status bit
     * HasWeapon is set) field_0x238 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Clears the status bit AirAttack and the abilities Attack and UseWeapon, and calls fn_800A2CE4
     * with field_0x23C. m_player and field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Marks the command as received for command types 0x102 and 0x103. command must be non-null
     * (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Dispatches on m_state (0: requests behaviour 2 when fn_800A9E1C succeeds; 2: calls
     * fn_8007A5B8, resets m_timer to 0.3f and calls fn_800AA7B8(1.0f) when UnkSlot17() returns
     * true, and requests behaviour 2 when m_timer <= 0.0f; 3: sets m_state = 4; 4: calls
     * fn_80093AF8(m_player, 2.0f * dt), calls fn_800AA7B8(1.0f) when UnkSlot17() returns true, and
     * sets m_timer = 0.125f and m_state = 5 when UnkSlot16() returns false; 5: decrements m_timer
     * and requests behaviour 2 when m_timer <= 0.0f; 6: sets m_state = 7; 7: calls
     * fn_80093AF8(m_player, 2.0f * dt) and sets m_timer = 0.125f and m_state = 5 when UnkSlot16()
     * returns false). Exits to behaviour 2 (Fall) when m_hasWeapon is true and the status bit
     * HasWeapon is clear; otherwise calls fn_80079720 and fn_8009728C(m_player, 0). m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);
    virtual void fn_80076CA4();

    /* Behaviour factory callbacks registered in lbl_804AF784 (USA (GUPE8P) 0x804AF784). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void Init(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Turns the player toward fn_80093FC0's direction via fn_80093BA0 when the status bit
     * ParallelMove is set, or calls fn_80093AF8 otherwise, at rate 2.0f * dt. */
    void fn_8007A5B8(float dt);

    /* 0x1C */ int m_state;
    /* 0x20 */ float m_timer;
    /* 0x24 */ bool m_hasWeapon;
};
CHECK_SIZEOF(AirAttack, 0x28);

} // namespace Behavior
} // namespace Player

extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF784;

#endif
