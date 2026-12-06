#ifndef GAME_PLAYERTARGETBASE_H
#define GAME_PLAYERTARGETBASE_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

class Target;

namespace Player {
class PlayerBase;

/* Player::PlayerTargetBase (class name from RTTI): base class for player target tracking and
 * lock-on queries (USA 0x80206574..0x80206F20). Owns a shared_ptr to the PlayerBase at 0x04, the
 * player's own registered Target at 0x0C (created in the constructor with mask 0x80000), and a
 * smoothed lean angle at 0x14. Preconditions: the owner shared_ptr passed to the constructor must
 * be non-null; UnkSlot1 dereferences owner->field_0x60 without a null check and, when flag 0x10 is
 * set without 0x45, locks owner->field_0x258 and calls GetPosition without a null check;
 * fn_802065D8 and fn_80206814 dereference the TargetSearchList returned by
 * fn_80060058()->CreateSearchList() without a null check. */
class PlayerTargetBase {
  public:
    explicit PlayerTargetBase(const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerTargetBase();

    /* Updates the player's own Target position and bit-0 active flag, and steps the smoothed lean
     * angle field_0x14 (behaviour from body; called by Player::Executer at 0x800A7D78). */
    virtual void UnkSlot1();
    /* Returns false in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual bool UnkSlot2();
    /* Returns false in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual bool UnkSlot3();
    /* No-op in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual void UnkSlot4(const Fn8040Vector3 &arg0, float arg1);
    /* Returns the zero vector (lbl_805E07A0) in the base class. */
    virtual Fn8040Vector3 UnkSlot5();
    /* Returns the zero vector (lbl_805E07A0) in the base class. */
    virtual Fn8040Vector3 UnkSlot6();
    /* Returns an empty weak_ptr<Target> in the base class. */
    virtual boost::weak_ptr<Target> UnkSlot7();
    /* Returns an empty weak_ptr<Target> in the base class. */
    virtual boost::weak_ptr<Target> UnkSlot8();
    /* Transforms vector into world space via fn_80079628(m_owner.get(), &vector) (behaviour from
     * body). */
    virtual Fn8040Vector3 UnkSlot9(const Fn8040Vector3 &vector);

    /* Returns the smoothed lean angle at 0x14 (behaviour from body; placeholder name). */
    float fn_80206AD4();
    /* Searches for the nearest target with flags 0x400 (excluding m_target) in the forward or
     * input-direction cone within range 150.0f (behaviour from body; placeholder name). */
    boost::weak_ptr<Target> fn_80206814(const Fn8040Vector3 &direction);
    /* Searches for the nearest target matching mask (excluding m_target) in the cone around
     * direction from position (behaviour from body; placeholder name). */
    boost::weak_ptr<Target> fn_802065D8(const Fn8040Vector3 &position,
                                        const Fn8040Vector3 &direction, u32 mask, float coneLimit);
    /* Returns a weak_ptr to this player's own Target at 0x0C (behaviour from body). */
    boost::weak_ptr<Target> fn_80206574();

  protected:
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ boost::shared_ptr<Target> m_target;
    /* 0x14 */ float field_0x14;

  private:
    /* Copying is disabled: PlayerTargetBase owns a registered Target and is managed via base
     * pointer. Declared and not defined. */
    PlayerTargetBase(const PlayerTargetBase &);
    PlayerTargetBase &operator=(const PlayerTargetBase &);
};
CHECK_SIZEOF(PlayerTargetBase, 0x18);

} // namespace Player

#endif
