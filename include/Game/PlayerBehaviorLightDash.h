#ifndef GAME_PLAYERBEHAVIORLIGHTDASH_H
#define GAME_PLAYERBEHAVIORLIGHTDASH_H

#include "Game/PlayerBehavior.h"
#include "Game/AudioLoopHandle.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::LightDash (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player light-dash behaviour with id 0x14 (0x5C bytes in USA (GUPE8P); 0x60 bytes in Japan
 * (GUPJ8P) and PAL (GUPP8P)). Parameter, helper and private member names are inferred. */
class LightDash : public Behavior {
  public:
    /* Leaves m_dir, m_targetPos, m_dist and (in Japan/PAL) m_stuckTimer uninitialized;
     * Initialize() must run before Update() or fn_802EB454(). */
    LightDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LightDash();
    /* Returns true when the ability LightDash is set and m_player->field_0x24C->GetNearestTarget()
     * locks a live Target with flag bit 0x8 set. m_player and m_player->field_0x24C (when the
     * ability is set) must be non-null (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters LightDash: clears the status bits OnGround and IgnoreSearchPathUntilLeft, sets the
     * status bits KeepRotation, KeepGroundNormal and BehaviorAttack, copies field_0xE8 to
     * field_0x1C8, requests motion state 6 with argument 0.0f via
     * m_player->field_0x230->fn_8006CB7C, starts trail effect 5.0f via fn_800A2D54 and attack 5 via
     * fn_80077950, captures m_target from m_player->field_0x24C->GetNearestTarget(), computes
     * m_targetPos from m_target.lock()->fn_801E73EC(&m_player->m_position) (must lock non-null,
     * unchecked) and m_dir toward it, resets m_dist (and Japan/PAL m_stuckTimer) to 0.0f, and
     * starts looped sound 0xE on m_player->field_0x240 into m_sound. m_player and its field_0x230,
     * field_0x234, field_0x23C, field_0x240 and field_0x24C must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits LightDash: clears the status bits KeepRotation, KeepGroundNormal and BehaviorAttack,
     * stops trail effect via fn_800A2D30 and attack via fn_8007792C, scales m_player->field_0x18 by
     * 0.5f * (m_dist / s_searchRange) + 0.5f, and stops m_sound. m_player, m_player->field_0x234
     * and m_player->field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Advances along the chain of targets: updates velocity along the unit direction to
     * m_targetPos, checks clearance via fn_80089764() (requesting behaviour 2 and returning early
     * if blocked; the executer may decline), steps player position via fn_80079720(), and when the
     * dot product of direction-to-target and player forward is negative advances through targets
     * (sending a UseCommand to each target's owner if live and searching for the next target via
     * fn_80089A4C(); if m_target expires, restores dir = m_dir, requests behaviour 2 and breaks out
     * of the loop, still updating position/rotation/collision below). Updates m_position,
     * m_rotation (fn_80093D34), collision (fn_8009728C) and clears the status bit OnGround. In
     * Japan (GUPJ8P) and PAL (GUPP8P), if squared displacement from field_0xD0 to m_position is
     * below s_stuckDist^2, accumulates m_stuckTimer by dt and requests behaviour 2 once > 1.0f
     * (returning early); otherwise resets m_stuckTimer to 0.0f. m_player, m_player->field_0x22C (on
     * transition requests), m_player->field_0x24C (in fn_80089A4C) and m_target.lock() inside the
     * advance loop after !m_target.expired() must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a LightDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Searches from one unit along dir from pos in a 45-degree cone via
     * m_player->field_0x24C->FindTargetInCone (mask 8, cos(45 deg)) and returns the target if live,
     * active (flag bit 0 set) and closer than s_searchRange; otherwise returns an empty weak_ptr.
     * m_player and m_player->field_0x24C must be non-null (unchecked). */
    boost::weak_ptr<Target> fn_80089A4C(const Vector3 &pos, const Vector3 &dir);
    /* Tests the segment from m_player->m_position to m_targetPos with fn_800979E8 (mask 0x1A93,
     * flags 0x40000, mode 2). Returns true if no hit (distance <= 0.0f) or if the hit collision
     * object has not expired and its field_0x4 is 4 or 5 (colli.lock() must be non-null when
     * !colli.expired(), unchecked); false otherwise. m_player must be non-null (unchecked). */
    bool fn_80089764();

    /* 0x1C */ boost::weak_ptr<Target> m_target;
    /* 0x24 */ Vector3 m_dir;
    /* 0x30 */ Vector3 m_targetPos;
    /* 0x3C */ float m_dist;
#if !defined(VERSION_GUPE8P)
    /* 0x40 */ float m_stuckTimer;
    /* 0x44 */ AudioLoopHandle m_sound;
#else
    /* 0x40 */ AudioLoopHandle m_sound;
#endif
};
#if !defined(VERSION_GUPE8P)
CHECK_SIZEOF(LightDash, 0x60);
#else
CHECK_SIZEOF(LightDash, 0x5C);
#endif

} // namespace Behavior
} // namespace Player

/* LightDash's behaviour record (placeholder name, USA (GUPE8P) address 0x804B08F4). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B08F4;

#endif
