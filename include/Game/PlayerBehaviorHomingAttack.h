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
 * payload for HomingAttack (id 0x8). Member name and layout inferred from
 * HomingAttack::Initialize. */
class InitializeArgsHomingAttack : public InitializeArgs {
  public:
    /* Takes target by value: HomingAttackCommand::fn_801D9CFC (USA (GUPE8P) 0x8009C59C) copies the
     * weak_ptr into a temporary before calling the constructor at 0x8009C6C0. */
    InitializeArgsHomingAttack(boost::weak_ptr<Target> target)
        : InitializeArgs(8), field_0x8(target) {}
    virtual ~InitializeArgsHomingAttack() {}

    /* 0x08 */ boost::weak_ptr<Target> field_0x8;
};
CHECK_SIZEOF(InitializeArgsHomingAttack, 0x10);

/* Player::Behavior::HomingAttack (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the HomingAttack behaviour with id 0x8 (0x30 bytes). Parameter, helper and private member
 * names are inferred. */
class HomingAttack : public Behavior {
  public:
    /* Leaves m_state, m_turnRate and m_timer uninitialized; Initialize() must run before
     * Update(). */
    HomingAttack(const boost::shared_ptr<PlayerBase> &player);
    virtual ~HomingAttack();
    /* Returns lbl_804F1834[m_player->GetCharacter()].field_0x8. m_player must be non-null
     * (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters HomingAttack from args (dynamic_cast to InitializeArgsHomingAttack, unchecked): copies
     * m_target, calls fn_80085170(), sets m_turnRate = 8.0f, sets flags, plays motion 0xC, binds
     * collision and attack callbacks, calls fn_800A2D54(field_0x23C, 5.0f) and
     * fn_80077950(field_0x234, 7), and resets m_state and m_timer. m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits HomingAttack: clears flags and collision callback, calls fn_800A2D30(field_0x23C),
     * clears the status bit BehaviorAttack and calls fn_8007792C(field_0x234) when nextId != 9
     * (HomingJump), and clears the attack callback via fn_800778B8. m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Advances homing steering, acceleration, and state transitions (state 1 -> Fall, state 2 ->
     * HomingJump(false), state 3 -> HomingJump(true); expired/inactive target or timer > 10.0f ->
     * Fall). m_player and m_player->field_0x22C (on transition) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a HomingAttack for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty callback stored in the second slot of HomingAttack's behaviour record
     * (lbl_804B03E0). */
    static void fn_80084E10(const boost::shared_ptr<PlayerBase> &player);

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

} // namespace Behavior
} // namespace Player

/* Behaviour table record for HomingAttack (USA (GUPE8P) 0x804B03E0). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B03E0;

#endif
