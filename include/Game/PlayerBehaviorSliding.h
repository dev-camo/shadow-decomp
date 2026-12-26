#ifndef GAME_PLAYERBEHAVIORSLIDING_H
#define GAME_PLAYERBEHAVIORSLIDING_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Sliding (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player sliding behaviour with id 0x7 (0x28 bytes). Parameter, helper, and private member
 * names are inferred. */
class Sliding : public Behavior {
  public:
    /* Leaves m_savedRadius, m_state, and m_slowFrames uninitialized; Initialize() must run before
     * Update() or fn_802EB454(). */
    Sliding(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Sliding();
    /* Returns previousId != 0x7 (rejects re-entering Sliding from itself). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Sliding: sets the status bits Gravity and Sliding and the ability Jump, plays motion 8
     * (blend 10.0f) with playback rate 1.0f, saves m_player->m_radius into m_savedRadius, resets
     * m_state = 0 and m_slowFrames = 0 (required before Update()/fn_802EB454() read them), plays
     * sound 9 on m_player->field_0x240, and activates the slide effect/attack (fn_8008D9B0).
     * m_player, m_player->field_0x230, m_player->field_0x234, m_player->field_0x23C, and
     * m_player->field_0x240 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Requires Initialize() to have initialized m_savedRadius before calling. Exits Sliding: clears
     * the status bits Gravity and Sliding, resets the ability Jump, restores m_player->m_radius =
     * m_savedRadius, and stops the slide effect/attack (fn_8008D960). m_player,
     * m_player->field_0x234, and m_player->field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Requires Initialize() to have initialized m_savedRadius before handling command 0x104 or
     * 0x113.
     * - Command 0x104: if fn_8008D888() returns true, builds normalized (fn_80079698 * 2.0f -
     *   fn_800796DC) and requests Jump via fn_800A7F14(InitializeArgsJump(dir)) (the executer can
     *   decline, leaving Sliding active); always marks the command as received.
     * - Command 0x113: if fn_8008D888() returns false, plays sound 0 on m_player->field_0x240 and
     *   marks the command as received.
     * command, m_player, m_player->field_0x22C (on 0x104 when fn_8008D888() is true), and
     * m_player->field_0x240 (on 0x113 when fn_8008D888() is false) must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Requires Initialize() to have initialized m_savedRadius, m_state, and m_slowFrames before the
     * first call. Dispatches state 0 (fn_8008DA84) or state 1 (fn_8008DA10), then mirrors the
     * status bit OnGround onto the ability Jump and projects m_player->field_0x18 onto
     * m_player->field_0x1C8 via fn_8040F990; when the parallel component's squared length exceeds
     * the perpendicular component's, requests Ground (InitializeArgsGround(false)) if the status
     * bit OnGround is set or behaviour 2 (InitializeArgs(2)) otherwise (in either case the executer
     * can decline, leaving Sliding active). In state 1, once the radius is restored, fn_8008DA10()
     * requests Ground and returns to this tail, which still runs even when the first request
     * succeeds (the executer holds a shared pointer to the running behaviour across Update()) and
     * can therefore issue a second behaviour request in the same frame that supersedes the first;
     * preserve this order. m_player, m_player->field_0x22C (when a transition is requested), and
     * sub-pointers used by fn_8008DA84/fn_8008DA10 must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a Sliding for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 0 update (sliding): lowers the radius, steers velocity with player rotation or
     * fn_80093BA0, updates physics, and either transitions to state 1 (when m_slowFrames > 0,
     * speed^2 < 22500.0f, and fn_8008D888() is true) or clamps velocity to 150.0f. */
    void fn_8008DA84(float dt);
    /* State 1 update (standing up): raises the radius toward m_savedRadius; when complete,
     * requests Ground (InitializeArgsGround(false)), then updates physics and returns to the rest
     * of Sliding::Update(), where the velocity check still runs and may issue a second behaviour
     * request in the same frame that supersedes the first. */
    void fn_8008DA10(float dt);
    /* Starts the slide trail effect (fn_800A2D54), sets the status bit BehaviorAttack, and
     * activates attack
     * 6. */
    void fn_8008D9B0();
    /* Stops the slide trail effect (fn_800A2D30), clears the status bit BehaviorAttack, and ends
     * attack. */
    void fn_8008D960();
    /* Steps m_player->m_radius down toward s_minRadius (when lower is true) or up toward
     * m_savedRadius (when lower is false) by s_radiusStep; returns true when the target is
     * reached. */
    bool fn_8008D8C4(bool lower);
    /* Checks overhead clearance via fn_80096D3C(m_player, 2.0f * m_savedRadius -
     * m_player->m_radius). */
    bool fn_8008D888();

    /* 0x1C */ float m_savedRadius;
    /* 0x20 */ int m_state;
    /* 0x24 */ int m_slowFrames;
};
CHECK_SIZEOF(Sliding, 0x28);

} // namespace Behavior
} // namespace Player

/* Sliding's behaviour record (placeholder name, USA GUPE8P address 0x804B0D08). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0D08;

#endif
