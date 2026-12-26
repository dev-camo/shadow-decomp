#ifndef GAME_PLAYERBEHAVIORSLIDING_H
#define GAME_PLAYERBEHAVIORSLIDING_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Sliding (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player sliding behaviour (0x28 bytes). Parameter, helper, and private member names are
 * inferred. */
class Sliding : public Behavior {
  public:
    /* Leaves m_savedRadius, m_state, and m_slowFrames uninitialized; Initialize() must run before
     * Update() or Finalize(). */
    Sliding(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Sliding();
    /* Returns previousId != Type::Sliding (rejects re-entering Sliding from itself). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Sliding: sets the status bits Gravity and Sliding and the ability Jump, plays
     * STATE_SLIDING (blend 10.0f) with the motion parameter 1.0f, saves m_player->m_radius into
     * m_savedRadius, resets m_state = 0 and m_slowFrames = 0 (required before Update()/Finalize()
     * read them), plays sound 9 on m_player->m_sound, and activates the slide effect/attack
     * (fn_8008D9B0). m_player, m_player->m_motion, m_player->m_attack, m_player->m_effect, and
     * m_player->m_sound must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Requires Initialize() to have initialized m_savedRadius before calling. Exits Sliding: clears
     * the status bits Gravity and Sliding, resets the ability Jump, restores m_player->m_radius =
     * m_savedRadius, and stops the slide effect/attack (fn_8008D960). m_player, m_player->m_attack,
     * and m_player->m_effect must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Requires Initialize() to have initialized m_savedRadius before handling command 0x104 or
     * 0x113.
     * - Command 0x104: if fn_8008D888() returns true, builds normalized (PlayerBase::GetUp * 2.0f -
     *   PlayerBase::GetForward) and requests Jump via
     *   Executer::ChangeBehavior(InitializeArgsJump(dir)) (the executer can decline, leaving
     *   Sliding active); always marks the command as received.
     * - Command 0x113: if fn_8008D888() returns false, plays sound 0 on m_player->m_sound and marks
     *   the command as received.
     * command, m_player, m_player->m_executer (on 0x104 when fn_8008D888() is true), and
     * m_player->m_sound (on 0x113 when fn_8008D888() is false) must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Requires Initialize() to have initialized m_savedRadius, m_state, and m_slowFrames before the
     * first call. Dispatches state 0 (fn_8008DA84) or state 1 (fn_8008DA10), then mirrors the
     * status bit OnGround onto the ability Jump and projects m_player->field_0x18 onto
     * m_player->m_normal via fn_8040F990; when the parallel component's squared length exceeds the
     * perpendicular component's, requests Ground (InitializeArgsGround(false)) if the status bit
     * OnGround is set or Fall otherwise (in either case the executer can decline, leaving Sliding
     * active). In state 1, once the radius is restored, fn_8008DA10() requests Ground and returns
     * to this tail, which still runs even when the first request succeeds (the executer holds a
     * shared pointer to the running behaviour across Update()) and can therefore issue a second
     * behaviour request in the same frame that supersedes the first; preserve this order. m_player,
     * m_player->m_executer (when a transition is requested), and sub-pointers used by
     * fn_8008DA84/fn_8008DA10 must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a Sliding for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 0 update (sliding): lowers the radius, steers velocity with player rotation or
     * TurnToDirection, updates physics, and either transitions to state 1 (when m_slowFrames > 0,
     * speed^2 < 22500.0f, and fn_8008D888() is true) or clamps velocity to 150.0f. */
    void fn_8008DA84(float dt);
    /* State 1 update (standing up): raises the radius toward m_savedRadius; when complete,
     * requests Ground (InitializeArgsGround(false)), then updates physics and returns to the rest
     * of Sliding::Update(), where the velocity check still runs and may issue a second behaviour
     * request in the same frame that supersedes the first. */
    void fn_8008DA10(float dt);
    /* Starts the slide trail effect (fn_800A2D54), sets the status bit BehaviorAttack, and starts
     * the attack KIND_SLIDING. */
    void fn_8008D9B0();
    /* Stops the slide trail effect (fn_800A2D30), clears the status bit BehaviorAttack, and ends
     * the attack. */
    void fn_8008D960();
    /* Steps m_player->m_radius down toward s_minRadius (when lower is true) or up toward
     * m_savedRadius (when lower is false) by s_radiusStep; returns true when the target is
     * reached. */
    bool fn_8008D8C4(bool lower);
    /* Checks overhead clearance via HasHeadroom(m_player, 2.0f * m_savedRadius -
     * m_player->m_radius). */
    bool fn_8008D888();

    /* 0x1C */ float m_savedRadius;
    /* 0x20 */ int m_state;
    /* 0x24 */ int m_slowFrames;
};
CHECK_SIZEOF(Sliding, 0x28);

extern const BehaviorDesc g_slidingBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
