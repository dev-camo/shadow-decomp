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
    /* Constructs AirAttack with name "AirAttack" and behaviour id 0x1A. Leaves m_state, m_timer
     * and m_hasWeapon uninitialized in the matching build (matching the native constructor;
     * fn_802EB4B8 initializes m_state, m_hasWeapon, and m_timer when entering state 2 before
     * Update runs). Non-MWCC portable builds zero-initialize the scalar members. */
    explicit AirAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~AirAttack();
    /* Returns true when previousId != 0x1A (prevents re-entering AirAttack from itself). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Resets m_state = 0, sets player flag 0x1D and field_0xA0 bits 6 and 7, dispatches by weapon
     * category (field_0x238->UnkSlot6()) when flag 0x1F is set (otherwise plays motion 0x21 and
     * clears m_hasWeapon), and notifies the effect task via fn_800A2D08. m_player, field_0x230,
     * field_0x23C and (when flag 0x1F is set) field_0x238 must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Clears player flag 0x1D and field_0xA0 bits 6 and 7, and notifies the effect task via
     * fn_800A2CE4. m_player and field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Marks command->m_flags |= 2 for command types 0x102 and 0x103. command must be non-null
     * (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances m_state (0: unarmed wait for fn_800A9E1C; 2: gun/ranged air shot with 0.3s timer;
     * 3/4/5: melee/burst attack waiting for UnkSlot16() to clear plus 0.125s follow-through;
     * 6/7/5: alternate weapon attack waiting for UnkSlot16() plus 0.125s follow-through); exits to
     * behaviour 2 (Fall) when finished or when m_hasWeapon is true and flag 0x1F clears; otherwise
     * calls fn_80079720 and fn_8009728C(m_player, 0). m_player and referenced sub-tasks must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    virtual void fn_80076CA4();

    /* Behaviour factory callbacks registered in s_airAttackRecord (USA (GUPE8P) 0x804AF784). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void Init(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Turns the player toward the camera/aim direction (fn_80093FC0) when flag 0x3C is set, or
     * toward movement velocity (fn_80093AF8) otherwise, at rate 2.0f * dt. */
    void fn_8007A5B8(float dt);

    /* 0x1C */ int m_state;
    /* 0x20 */ float m_timer;
    /* 0x24 */ bool m_hasWeapon;
};
CHECK_SIZEOF(AirAttack, 0x28);

extern const UnkBehaviorRecord_80521CC8 s_airAttackRecord;

} // namespace Behavior
} // namespace Player

#endif
