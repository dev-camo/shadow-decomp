#ifndef GAME_PLAYERBEHAVIORHOMINGJUMP_H
#define GAME_PLAYERBEHAVIORHOMINGJUMP_H

#include "Game/PlayerBehavior.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsHomingJump (class name from RTTI at USA (GUPE8P) 0x804B047C,
 * with Player::Behavior::InitializeArgs as its only base): the arguments for HomingJump (id 0x9),
 * 0x18 bytes. Its inline constructor (USA 0x800857B0) passes 9 to InitializeArgs, copies the
 * vector at 0x8, and stores the flag at 0x14; its inline destructor (USA 0x80085754) is emitted
 * out of line in PlayerBehaviorHomingAttack. */
class InitializeArgsHomingJump : public InitializeArgs {
  public:
    InitializeArgsHomingJump(const Vector3 &arg0, bool arg1)
        : InitializeArgs(9), field_0x8(arg0), field_0x14(arg1) {}
    virtual ~InitializeArgsHomingJump() {}

    /* 0x08 */ Vector3 field_0x8;
    /* 0x14 */ bool field_0x14;
};
CHECK_SIZEOF(InitializeArgsHomingJump, 0x18);

/* Player::Behavior::HomingJump (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player homing-jump behaviour with id 0x9 (0x30 bytes). Parameter and private member
 * names are inferred. */
class HomingJump : public Behavior {
  public:
    /* Leaves m_state, m_timer, and m_accel uninitialized; Initialize() must run before
     * Update(). */
    HomingJump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~HomingJump();
    /* Returns previousId != 0x9 (rejects re-entering HomingJump from itself). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters HomingJump: dynamic_casts args to const InitializeArgsHomingJump & (throws
     * std::bad_cast on a mismatched dynamic type), falls back to m_player->field_0xE8 when the
     * squared length of field_0x8 is < 0.0001f, sets m_timer = 0.75f, scales m_player->field_0x18
     * and m_accel (200.0f / 180.0f when field_0x14 is true, else 150.0f / 100.0f), clears the
     * status bit OnGround, sets the status bits Gravity and BehaviorAttack and the abilities
     * HomingAttack and Attack, calls fn_80077950(m_player->field_0x234, 4), plays motion 0x1D with
     * blend 2.0f, sets m_state = 0 (required before Update() reads it), and calls fn_8034DF48(1,
     * m_player->field_0x54). m_player, m_player->field_0x230, and m_player->field_0x234 must be
     * non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits HomingJump: clears the status bits Gravity and BehaviorAttack, resets the abilities
     * HomingAttack and Attack, and calls fn_8007792C(m_player->field_0x234). m_player and
     * m_player->field_0x234 must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty command-handler override. */
    virtual void fn_80072420(CharCommand *command);
    /* Requires Initialize() to have initialized m_state, m_timer, and m_accel before the first
     * call. When m_state == 0, decrements m_timer by dt and either increments m_state (when m_timer
     * < 0.0f) or adds m_accel to m_player->field_0x24 via Vector3::Add. Always calls
     * m_player->fn_80079720() and fn_8009728C(m_player, 0); if fn_800B7B58(m_player) returns true,
     * requests behaviour 2 via m_player->field_0x22C->fn_800A7F14(InitializeArgs(2)) and returns;
     * otherwise, if the status bit OnGround is set, requests behaviour 3 via
     * fn_800A7F14(InitializeArgs(3)) (in either case the executer can decline, leaving HomingJump
     * active). m_player and m_player->field_0x22C (when a transition is requested) must be non-null
     * (unchecked). */
    virtual void Update(float dt);

    /* Allocates a HomingJump for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_state;
    /* 0x20 */ float m_timer;
    /* 0x24 */ Vector3 m_accel;
};
CHECK_SIZEOF(HomingJump, 0x30);

} // namespace Behavior
} // namespace Player

/* HomingJump's behaviour record (placeholder name, USA GUPE8P address 0x804B04CC). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B04CC;

#endif
