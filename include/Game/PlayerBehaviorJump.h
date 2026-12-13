#ifndef GAME_PLAYERBEHAVIORJUMP_H
#define GAME_PLAYERBEHAVIORJUMP_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Jump (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the Jump behaviour with id 5 (0x44 bytes). Parameter, helper and private member names are
 * inferred. */
class Jump : public Behavior {
  public:
    /* Leaves m_state, m_jumpDir, m_holdTimer, m_facing and m_noLandFrames uninitialized;
     * fn_802EB4B8() must run before Update(). */
    Jump(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Jump();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Jump from args (dynamically cast to InitializeArgsJump, unchecked non-null). Sets
     * jump direction, velocity, motion and attack state according to previousId and player flags.
     * m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits Jump: clears jump/air/attack flags, stops attack via fn_8007792C, and marks the
     * jump-ball effect (field_0x230->field_0x28[0]) for removal when still alive. m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles command 0x105 by clearing m_flags bit 4, zeroing m_holdTimer, and setting
     * command->m_flags |= 2. command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances Jump through states 0-4, applying hold boost, gravity/steering, motion transitions,
     * and landing/fall transitions. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override of Behavior::fn_80076CA4. */
    virtual void fn_80076CA4();

    /* Allocates a Jump for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of Jump's behaviour record (lbl_804B0694). */
    static void fn_800870D8(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Plays motion 0xC (blend 2.0f) and spawns the character's jump-ball effect into
     * m_player->field_0x230->field_0x28[0] when that weak pointer has expired. */
    void fn_80087128();

    /* 0x1C */ int m_state;
    /* 0x20 */ Fn8040Vector3 m_jumpDir;
    /* 0x2C */ float m_holdTimer;
    /* 0x30 */ UnkBitFlags_80014E04 m_flags;
    /* 0x34 */ Fn8040Vector3 m_facing;
    /* 0x40 */ int m_noLandFrames;
};
CHECK_SIZEOF(Jump, 0x44);

} // namespace Behavior
} // namespace Player

/* Jump's behaviour record (placeholder name, USA (GUPE8P) address 0x804B0694). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0694;

#endif
