#ifndef GAME_PLAYERBEHAVIORAIRATTACK_H
#define GAME_PLAYERBEHAVIORAIRATTACK_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::AirAttack (class name from RTTI at USA (GUPE8P) 0x804AF790, with
 * Player::Behavior::Behavior as its only base): player aerial attack behaviour, 0x28 bytes. m_mode
 * has its name from the debug display of the E3 2005 prototype (G9SJ8P, 0x8009596C), which labels
 * it "Mode"; the other names are inferred. */
class AirAttack : public Behavior {
  public:
    /* Constructs AirAttack; leaves m_mode, m_timer and m_hasWeapon uninitialized, as the original
     * does. Initialize sets m_mode and m_hasWeapon on every path before Update runs, and m_timer
     * is set before every state that reads it (state 2 in Initialize; state 5 in states 4 and
     * 7). */
    explicit AirAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~AirAttack();
    /* Returns true when previousId != Type::AirAttack. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Resets m_mode = 0, sets the status bit AirAttack and the abilities Attack and UseWeapon,
     * dispatches on m_weapon->UnkSlot6() when the status bit HasWeapon is set (categories 1/2/6 ->
     * STATE_AIR_SHOT, UnkSlot8, m_timer = 0.3f, m_mode = 2; category 3 -> STATE_AIR_SHOT,
     * UnkSlot8, m_mode = 3; category 5 -> STATE_AIR_ATTACK_STICK; category 4 -> STATE_AIR_SHOT,
     * UnkSlot8, m_mode = 6; sets m_hasWeapon = true; otherwise plays STATE_AIR_ATTACK and clears
     * m_hasWeapon), and starts the air jet (Effect::StartAirJet). m_player, m_motion, m_effect and
     * (when the status bit HasWeapon is set) m_weapon must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Clears the status bit AirAttack and the abilities Attack and UseWeapon, and stops the air
     * jet. m_player and m_effect must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Marks the command as received for command types 0x102 and 0x103. command must be non-null
     * (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Dispatches on m_mode (0: requests Fall when IsMotionEnd succeeds; 2: calls fn_8007A5B8,
     * resets m_timer to 0.3f and calls SetMotionParameter(1.0f) when UnkSlot17() returns true, and
     * requests Fall when m_timer <= 0.0f; 3: sets m_mode = 4; 4: calls
     * TurnToMoveDirection(m_player, 2.0f * dt), calls SetMotionParameter(1.0f) when UnkSlot17()
     * returns true, and sets m_timer = 0.125f and m_mode = 5 when UnkSlot16() returns false; 5:
     * decrements m_timer and requests Fall when m_timer <= 0.0f; 6: sets m_mode = 7; 7: calls
     * TurnToMoveDirection(m_player, 2.0f * dt) and sets m_timer = 0.125f and m_mode = 5 when
     * UnkSlot16() returns false). Exits to Fall when m_hasWeapon is true and the status bit
     * HasWeapon is clear; otherwise calls PlayerBase::UpdatePosition and
     * MoveWithCollision(m_player, 0). m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    virtual void PrintDebug();

    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Turns the player toward GetCameraForward's direction via TurnToDirection when the status bit
     * ParallelMove is set, or calls TurnToMoveDirection otherwise, at rate 2.0f * dt. */
    void fn_8007A5B8(float dt);

    /* 0x1C */ int m_mode;
    /* 0x20 */ float m_timer;
    /* 0x24 */ bool m_hasWeapon;
};
CHECK_SIZEOF(AirAttack, 0x28);

extern const BehaviorDesc g_airAttackBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
