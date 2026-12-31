#ifndef GAME_PLAYER_PLAYERATTACK_H
#define GAME_PLAYER_PLAYERATTACK_H

#include "Game/Common/AttackCallback.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class AttackImpl;
class PlayerBase;

/* Player::Attack (class name from RTTI, with Task as its base): the attacks that the player makes
 * with the body. While one runs, a collision that deals damage follows a node of the player. The
 * constructor (USA (GUPE8P) 0x80077B1C) names the task "Attack" and stores it in the player's
 * m_attack; the destructor (0x80077A34) clears that pointer again. The player must not be null
 * (unchecked). The method names are inferred. */
class Attack : public Task {
  public:
    /* The attacks. The table in PlayerAttack.cpp has a row for each: the node that the collision
     * follows, its radius, its damage and what it counts as. The names are inferred from these
     * nodes and from the behaviours that start the attacks. */
    enum Kind {
        KIND_LEFT_HAND,
        KIND_RIGHT_HAND,
        KIND_LEFT_FOOT,
        KIND_RIGHT_FOOT,
        KIND_JUMP, /* rolled up in the air: Jump, Fall, Launch and HomingJump */
        KIND_DASH, /* JumpDash, SpinDash and LightDash */
        KIND_SLIDING,
        KIND_HOMING_ATTACK,
        KIND_HEAD,
        KIND_EXTRA_PART, /* what only this character has: see PlayerMotion::NODE_EXTRA_1 */
        KIND_CHAOS_BLAST,
        KIND_CHAOS_CONTROL,
        KIND_MAX
    };

    /* What hits in an attack that a motion starts. The PS2 release (SLUS-21261) reads it as one
     * byte from the motion's event (names inferred from the kinds that belong to them). */
    enum Part {
        PART_LEFT_HAND = 0,
        PART_RIGHT_HAND = 1,
        PART_LEFT_FOOT = 2,
        PART_RIGHT_FOOT = 3,
        PART_HEAD = 5,
        PART_EXTRA = 6
    };

    Attack(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Attack();
    virtual void Update(float dt);

    /* Starts an attack. The one that runs goes on when it is of the same kind and is replaced
     * otherwise. */
    void Start(Kind kind);
    /* Starts the attack of a motion with its own damage. Any part that has no enumerator gives
     * KIND_JUMP. arg1, the second word of the motion's event, is not used. */
    void Start(Part part, int arg1, float damage);
    /* Ends the attack, if one runs. */
    void End();
    /* Changes the radius of the attack that runs. The next one starts with its kind's radius. */
    void SetRadius(float radius);
    /* Sets or clears what is called after each hit, in this attack and in later ones. */
    void SetCallback(const AttackCallback &callback);
    void ClearCallback();

    /* 0x28 */ boost::scoped_ptr<AttackImpl> m_impl;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C]; /* nothing reads it */
};
CHECK_SIZEOF(Attack, 0x30);

} // namespace Player

#endif
