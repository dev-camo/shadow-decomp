#ifndef GAME_PLAYER_PLAYERBEHAVIORFALL_H
#define GAME_PLAYER_PLAYERBEHAVIORFALL_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/System/BlockManage.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::Fall (class name from RTTI): the player falls until it is near the ground or
 * finds an edge to hang on, 0x60 bytes. The names of its functions and members are inferred. */
class Fall : public Behavior {
  public:
    Fall(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fall();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_FALL (blend 10.0f), except after HomingJump. After Jump, JumpDash and HomingJump
     * the attack of the spinning ball goes on (StartAttack), but not when the player jumped with an
     * object in its hands. The player looks for an edge to hang on after half a second, or at once
     * after Jump and JumpDash. After ChaosControl it stays where it is until the stage's blocks
     * around it are loaded. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Empty. */
    virtual void OnCommand(CharCommand *command);
    /* Moves the player, which the input can steer in the air. Requests EdgeHang for an edge that
     * FindHangEdge finds, and Landing when the ground is near (GetLandingDistance) or reached. The
     * effect of the attack is hidden as long as the player is. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Computes where the effect of the attack is: at NODE_EFFECT, but lower by the player's radius
     * and turned by -90 degrees about the x axis. */
    void UpdateEffectMatrix();
    /* Start and stop the attack KIND_JUMP with its effect. Both do nothing for a character that
     * does not attack while it falls (attacksWhileFalling in g_characterTable). */
    void StartAttack();
    void StopAttack();

    /* 0x1C */ float m_timer; /* seconds until the player looks for an edge */
    /* 0x20 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect; /* of the attack */
    /* 0x28 */ Matrix34 m_effectMatrix;
    /* The stage's blocks that the player waits for (see Initialize). */
    /* 0x58 */ boost::shared_ptr<TBlockManage::forBlockCheck> m_blockCheck;
};
CHECK_SIZEOF_GC(Fall, 0x60);
CHECK_SIZEOF_PS2(Fall, 0x80);

extern const BehaviorDesc g_fallBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
