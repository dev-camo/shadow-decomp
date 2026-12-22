#ifndef GAME_PLAYERBEHAVIORIDLE_H
#define GAME_PLAYERBEHAVIORIDLE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Idle (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player idle behaviour with id 0x0 (0x20 bytes). Parameter and private member names are
 * inferred. */
class Idle : public Behavior {
  public:
    /* Leaves m_idleCount uninitialized; fn_802EB4B8() must run before fn_80072420() handles
     * command 0x132. */
    Idle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Idle();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Idle: sets player flags 0x3E and 0, updates field_0xA0 bits (resets 0, sets 1, 3, 5,
     * 6, 7, and 9), enables motion mode via m_player->field_0x230->fn_800AA700(true), plays
     * motion 0 with blend 5.0f, and resets m_idleCount = 0 (required before fn_80072420() reads
     * it). m_player and m_player->field_0x230 must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits Idle: clears player flags 0, 0x3E, and 1, resets field_0xA0 bits 1, 3, 5, 6, 7, and 9,
     * and calls m_player->field_0x230->fn_800AA700(false). m_player and m_player->field_0x230 must
     * be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Requires fn_802EB4B8() to have initialized m_idleCount before handling command 0x132. For
     * command id 0x132, increments m_idleCount; when m_idleCount >= 5 and player flag 0x1E is
     * clear, resets m_idleCount = 0, calls m_player->field_0x230->fn_800AA7B8(-2.0f), and marks
     * command->m_flags |= 0x2; otherwise calls fn_800AA7B8(-1.0f). command, m_player, and
     * m_player->field_0x230 (when command->m_type == 0x132) must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Does nothing when player flag 0x47 is clear. Otherwise calls fn_80079720(m_player.get()) and
     * fn_8009728C(m_player, 0), sets player flag 1 iff fn_8009330C(m_player) is true, flag 0x1B is
     * clear, m_player->field_0x18 has squared length < 0.0001f, and flag 2 is set (clearing flag 1
     * otherwise), and then requests behaviour 2 via fn_800A7F14(InitializeArgs(2)) when flag 2 is
     * clear, or Ground via fn_800A7F14(InitializeArgsGround(false)) when
     * Vector3::LengthSquared(m_player->field_0x18) > 25.0f or flag 0x1B is set (in either case the
     * executer can decline, leaving Idle active). m_player and m_player->field_0x22C (when a
     * transition is requested) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates an Idle for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_idleCount;
};
CHECK_SIZEOF(Idle, 0x20);

} // namespace Behavior
} // namespace Player

/* Idle's behaviour record (placeholder name, USA GUPE8P address 0x804B0518). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0518;

#endif
