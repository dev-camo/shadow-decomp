#ifndef GAME_PLAYER_PLAYERBEHAVIORHOMINGATTACK_H
#define GAME_PLAYER_PLAYERBEHAVIORHOMINGATTACK_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
}
} // namespace System
} // namespace SonicteamUSA

namespace Player {

struct CollisionEventArgs;

namespace Behavior {

/* Player::Behavior::InitializeArgsHomingAttack (class name from RTTI): the arguments for
 * HomingAttack, 0x10 bytes. */
class InitializeArgsHomingAttack : public InitializeArgs {
  public:
    /* target is passed by value: HomingAttackCommand::Execute (USA (GUPE8P) 0x8009C59C) copies the
     * weak pointer before it calls the constructor (0x8009C6C0). */
    InitializeArgsHomingAttack(boost::weak_ptr<Target> target)
        : InitializeArgs(Type::HomingAttack), m_target(target) {}
    virtual ~InitializeArgsHomingAttack() {}

    /* 0x08 */ boost::weak_ptr<Target> m_target; /* name inferred */
};
CHECK_SIZEOF(InitializeArgsHomingAttack, 0x10);

/* Player::Behavior::HomingAttack (class name from RTTI): the player flies to a target, rolled up
 * into the spinning ball, and hits it, 0x30 bytes. The names of its functions, members and
 * enumerators are inferred. */
class HomingAttack : public Behavior {
  public:
    /* The modes after MODE_ATTACK say what the next Update requests. */
    enum Mode {
        MODE_ATTACK = 0,
        MODE_FALL,        /* Fall */
        MODE_REBOUND,     /* HomingJump */
        MODE_HIGH_REBOUND /* HomingJump, higher */
    };

    HomingAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~HomingAttack();
    /* True when the character has this attack (hasHomingAttack in g_characterTable). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Announces the attack to the target, plays STATE_SPIN (blend 0.0f) and starts a belt
     * (Effect::StartBelt, width 5.0f) and the attack KIND_HOMING_ATTACK. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Leaves the attack running when HomingJump is next. */
    virtual void Finalize(Type::Id nextId);
    /* Accelerates the player towards the target, to which it turns faster and faster. Requests Fall
     * when the target no longer exists or its flag 0x1 is clear, and after 10 seconds. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* The callback of the attack: sets the mode after a hit. An object with the defense 2
     * (CharaColliAttack::m_defense) gives MODE_HIGH_REBOUND when it is the target, and lets the
     * attack go on when it is not. Any other object gives MODE_REBOUND when the hit counted
     * (ATTACK_RESULT_FLAG_HIT), otherwise MODE_FALL. The object that was hit must exist
     * (unchecked). */
    void OnAttackHit(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Tells the target's character, if it has one, that the player attacks it. */
    void AnnounceAttack();
    /* Turns the player towards the target, by m_turnRate * dt at most about each axis. */
    void TurnToTarget(float dt);
    /* The player's m_collisionEventHandler: ends the attack in MODE_FALL when the player meets
     * something that cannot be hit (CharaColliManager::HasDamageCallback). */
    void OnCollision(CollisionEventArgs &args);

    /* 0x1C */ Mode m_mode;
    /* 0x20 */ boost::weak_ptr<Target> m_target;
    /* 0x28 */ float m_turnRate; /* in radians a second */
    /* 0x2C */ float m_timer;    /* seconds since the start */
};
CHECK_SIZEOF(HomingAttack, 0x30);

extern const BehaviorDesc g_homingAttackBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
