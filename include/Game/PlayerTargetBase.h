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
 * lock-on queries (USA 0x80206574..0x80206F20; method and member names inferred from bodies and
 * callers). Owns a shared_ptr to the PlayerBase at 0x04, the player's own registered Target at 0x0C
 * (created in the constructor with mask 0x80000), and a smoothed lean angle at 0x14. Preconditions:
 * the owner shared_ptr passed to the constructor must be non-null; Update dereferences
 * owner->field_0x60 without a null check and, when PlayerStatus::Drive is set without the status
 * bit KeepTargetPosition, locks owner->m_vehicle and calls GetPosition without a null check;
 * FindTargetInCone and FindHomingTarget dereference the TargetSearchList returned by
 * UnkTargetManager_80060058::Instance()->CreateSearchList() without a null check. */
class PlayerTargetBase {
  public:
    explicit PlayerTargetBase(const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerTargetBase();

    /* Updates the player's own Target position and bit-0 active flag, and steps the smoothed lean
     * angle m_leanAngle (called by Player::Executer at 0x800A7D78). */
    virtual void Update();
    /* Returns false in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual bool HasAimPos();
    /* Returns false in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual bool HasWeaponTarget();
    /* No-op in the base class (overridden by Player::Shadow::PlayerTarget). */
    virtual void SetAimOverride(const Vector3 &position, float duration);
    /* Returns the zero vector (lbl_805E07A0) in the base class. */
    virtual Vector3 GetAimPos();
    /* Returns the zero vector (lbl_805E07A0) in the base class. */
    virtual Vector3 GetSmoothedAimPos();
    /* Returns an empty weak_ptr<Target> in the base class. */
    virtual boost::weak_ptr<Target> GetWeaponTarget();
    /* Returns an empty weak_ptr<Target> in the base class. */
    virtual boost::weak_ptr<Target> GetNearestTarget();
    /* Transforms vector into world space via m_owner->TransformDirection(vector). */
    virtual Vector3 TransformToWorld(const Vector3 &vector);

    /* Returns the smoothed lean angle at 0x14 (USA (GUPE8P) 0x80206AD4). */
    float GetLeanAngle();
    /* Searches for the nearest target with flags 0x400 (excluding m_target) in the forward or
     * input-direction cone within 150 units (USA (GUPE8P) 0x80206814). */
    boost::weak_ptr<Target> FindHomingTarget(const Vector3 &direction);
    /* Searches for the nearest target matching mask (excluding m_target) in the cone around
     * direction from position (USA (GUPE8P) 0x802065D8). */
    boost::weak_ptr<Target> FindTargetInCone(const Vector3 &position, const Vector3 &direction,
                                             u32 mask, float coneLimit);
    /* Returns a weak_ptr to this player's own Target at 0x0C (USA (GUPE8P) 0x80206574). */
    boost::weak_ptr<Target> GetTarget();

  protected:
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ boost::shared_ptr<Target> m_target;
    /* 0x14 */ float m_leanAngle;

  private:
    /* Copying is disabled: PlayerTargetBase owns a registered Target and is managed via base
     * pointer. Declared and not defined. */
    PlayerTargetBase(const PlayerTargetBase &);
    PlayerTargetBase &operator=(const PlayerTargetBase &);
};
CHECK_SIZEOF(PlayerTargetBase, 0x18);

} // namespace Player

#endif
