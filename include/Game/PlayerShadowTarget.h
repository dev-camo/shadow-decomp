#ifndef GAME_PLAYERSHADOWTARGET_H
#define GAME_PLAYERSHADOWTARGET_H

#include "Game/PlayerTargetBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
class PlayerBase;

namespace Shadow {

class UnkPlayerShadowTargetImpl_800B7538;

/* Player::Shadow::PlayerTarget (class name from RTTI, base Player::PlayerTargetBase): Shadow's
 * target-tracking and weapon-aim implementation (USA 0x800B66A0..0x800B75DC). Holds a Pimpl object
 * at 0x18 (0x64 bytes) allocated in the constructor.
 * Preconditions: owner passed to the constructor must be non-null, and the constructor's
 * UnkPlayerShadowTargetImpl_800B7538 allocation must succeed (m_impl->Init is called immediately
 * without a null check). The constructor's Init helper dereferences
 * UnkObject_800B74B4::Instance()->FindRecord(lbl_8057D6A0.field_0xA8.field_0x0) without a null
 * check when m_target is non-null. UnkSlot1..UnkSlot9 require m_impl != 0; UnkSlot1 requires
 * m_owner->field_0x60 != 0, m_owner->field_0x230 != 0, a live target manager from fn_80060058(),
 * and a successful TargetSearchList allocation from CreateSearchList() (dereferenced without a null
 * check). UnkSlot5 and UnkSlot6 return cached aim vectors that the impl constructor leaves unset,
 * so UnkSlot1 must run at least once before calling them. */
class PlayerTarget : public PlayerTargetBase {
  public:
    explicit PlayerTarget(const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerTarget();

    /* Steps PlayerTargetBase::UnkSlot1() and updates Shadow's target search and aim state. */
    virtual void UnkSlot1();
    /* Returns bit 1 of the impl's flags (whether an aim position is active; behaviour inferred). */
    virtual bool UnkSlot2();
    /* Returns bit 0 of the impl's flags (whether a weapon target was acquired; inferred). */
    virtual bool UnkSlot3();
    /* Sets a timed override aim position and duration on the impl (behaviour inferred). */
    virtual void UnkSlot4(const Fn8040Vector3 &position, float duration);
    /* Returns the active aim position at impl+0x14 (behaviour inferred). */
    virtual Fn8040Vector3 UnkSlot5();
    /* Returns the smoothed aim position at impl+0x20 (behaviour inferred). */
    virtual Fn8040Vector3 UnkSlot6();
    /* Returns the acquired weapon target weak_ptr at impl+0x44 (behaviour inferred). */
    virtual boost::weak_ptr<Target> UnkSlot7();
    /* Returns the nearest cone target weak_ptr at impl+0x4C (behaviour inferred). */
    virtual boost::weak_ptr<Target> UnkSlot8();
    /* Rotates vector by the impl's aim pitch and yaw, then transforms it into world space. */
    virtual Fn8040Vector3 UnkSlot9(const Fn8040Vector3 &vector);

  private:
    /* Copying is disabled: owns a scoped_ptr to the impl object. Declared and not defined. */
    PlayerTarget(const PlayerTarget &);
    PlayerTarget &operator=(const PlayerTarget &);

    /* 0x18 */ boost::scoped_ptr<UnkPlayerShadowTargetImpl_800B7538> m_impl;
};
CHECK_SIZEOF(PlayerTarget, 0x1C);

} // namespace Shadow
} // namespace Player

/* Allocates and returns a new Player::Shadow::PlayerTarget for owner (behaviour from body;
 * placeholder name). */
extern "C" Player::PlayerTargetBase *
fn_800B66A0(const boost::shared_ptr<Player::PlayerBase> &owner);

#endif
