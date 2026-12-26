#ifndef GAME_PLAYERBEHAVIORHOMINGATTACK_H
#define GAME_PLAYERBEHAVIORHOMINGATTACK_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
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

/* Player::Behavior::InitializeArgsHomingAttack (class name and base from RTTI): InitializeArgs
 * payload for HomingAttack. Member name and layout inferred from HomingAttack::Initialize. */
class InitializeArgsHomingAttack : public InitializeArgs {
  public:
    /* Takes target by value: HomingAttackCommand::fn_801D9CFC (USA (GUPE8P) 0x8009C59C) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009C6C0. */
    InitializeArgsHomingAttack(boost::weak_ptr<Target> target)
        : InitializeArgs(Type::HomingAttack), field_0x8(target) {}
    virtual ~InitializeArgsHomingAttack() {}

    /* 0x08 */ boost::weak_ptr<Target> field_0x8;
};
CHECK_SIZEOF(InitializeArgsHomingAttack, 0x10);

/* Player::Behavior::HomingAttack (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the HomingAttack behaviour (0x30 bytes). Parameter, helper and private member names are
 * inferred. */
class HomingAttack : public Behavior {
  public:
    /* Leaves m_state, m_turnRate and m_timer uninitialized; Initialize() must run before
     * Update(). */
    HomingAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~HomingAttack();
    /* Returns lbl_804F1834[m_player->GetCharacter()].field_0x8. m_player must be non-null
     * (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters HomingAttack from args (dynamic_cast to InitializeArgsHomingAttack, unchecked): copies
     * m_target, calls fn_80085170(), sets m_turnRate = 8.0f, sets flags, plays motion 0xC, binds
     * collision and attack callbacks, calls fn_800A2D54(m_effect, 5.0f) and fn_80077950(m_attack,
     * 7), and resets m_state and m_timer. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits HomingAttack: clears flags and collision callback, calls fn_800A2D30(m_effect), clears
     * the status bit BehaviorAttack and calls fn_8007792C(m_attack) when nextId != Type::HomingJump
     * (HomingJump), and clears the attack callback via fn_800778B8. m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Advances homing steering, acceleration, and state transitions (state 1 -> Fall, state 2 ->
     * HomingJump(false), state 3 -> HomingJump(true); expired/inactive target or timer > 10.0f ->
     * Fall). m_player and m_player->m_executer (on transition) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a HomingAttack for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Attack hit callback: locks param.field_0x8 and dereferences other->field_0x3C without a null
     * check (caller must pass a live CharaColliAttack in param.field_0x8). */
    void fn_80085344(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_80085170();
    void fn_80084EB0(float dt);
    void fn_80084E5C(CollisionEventArgs &args);

    /* 0x1C */ int m_state;
    /* 0x20 */ boost::weak_ptr<Target> m_target;
    /* 0x28 */ float m_turnRate;
    /* 0x2C */ float m_timer;
};
CHECK_SIZEOF(HomingAttack, 0x30);

extern const BehaviorDesc g_homingAttackBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
