#ifndef GAME_PLAYERBEHAVIORGROUNDATTACK_H
#define GAME_PLAYERBEHAVIORGROUNDATTACK_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::GroundAttack (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player ground-attack behaviour with id 0x19 (0x24 bytes). Parameter, helper and
 * private member names are inferred. */
class GroundAttack : public Behavior {
  public:
    /* Leaves m_comboStep uninitialized; Initialize() must run before Update(). */
    GroundAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~GroundAttack();
    /* Returns false when the status bit HasWeapon is set and m_player->m_weapon->UnkSlot6() != 5;
     * true otherwise. m_player and (when the status bit HasWeapon is set) m_player->m_weapon must
     * be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters GroundAttack: sets m_comboStep = 1, clears m_flags, sets the status bits
     * UpFollowsGround and Gravity and the ability Attack. When the status bit HasWeapon is set,
     * plays motion 0x1F (blend 0.0f) if m_player->m_weapon->UnkSlot6() == 5 and sets m_flags bit 4;
     * otherwise plays motion 0x1E (blend 0.0f). Installs fn_80084108 bound to a raw this pointer as
     * m_player->m_motionEventHandler (fn_802EB454() must clear it before GroundAttack is
     * destroyed). m_player, m_player->m_motion, and (when the status bit HasWeapon is set)
     * m_player->m_weapon must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits GroundAttack: clears the status bits Gravity and UpFollowsGround, resets the ability
     * Attack, clears m_player->m_motionEventHandler, and adds m_player->m_rootMove * 60.0f to
     * m_player->field_0x18. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles CharCommand types 0x102 (sets m_flags bit 2 when the status bit HoldObject is clear)
     * and 0x103 (resets m_flags bit 3), and marks them as received. command and (for 0x102)
     * m_player must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* When m_comboStep <= 2, adds m_player->m_inputVector * 400.0f to m_player->field_0x24 and
     * calls fn_80093AF8(m_player, 2.0f * dt). Runs m_player->UpdatePosition() and
     * fn_8009728C(m_player, 0), then checks m_flags bit 1 (if bit 2 is clear, requests behaviour
     * 0x12 when m_comboStep == 1, bit 3 is set and bit 4 is clear, else requests Ground via
     * InitializeArgsGround(false), and returns; if bit 2 is set, increments m_comboStep and resets
     * bits 2 and 1). Next requests behaviour 0 when m_flags bit 4 is set and the status bit
     * HasWeapon is clear; clears the status bits OnGround and Gravity when m_comboStep > 2 and the
     * status bit HasWeapon is clear, else requests behaviour 2 when the status bit OnGround is
     * clear; clears the status bits OnGround and Gravity and requests behaviour 3 when m_flags bit
     * 0 is set; otherwise requests behaviour 0 when fn_800A9E1C(m_player) succeeds. The executer
     * may decline any request. m_player and m_player->m_executer (when requesting a transition)
     * must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a GroundAttack for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: when event.field_0x0 ==
     * 0x5000, sets m_flags bit 1 for payload 1 or bit 0 for payload 5 (event.field_0x4 must be
     * non-null when field_0x0 == 0x5000, unchecked). */
    void fn_80084108(MotionEventArgs &event);

    /* 0x1C */ int m_comboStep;
    /* 0x20 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(GroundAttack, 0x24);

} // namespace Behavior
} // namespace Player

/* GroundAttack's behaviour record (placeholder name, USA (GUPE8P) address 0x804B011C). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B011C;

#endif
