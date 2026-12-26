#ifndef GAME_PLAYERBEHAVIORDEAD_H
#define GAME_PLAYERBEHAVIORDEAD_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::Dead (class name from RTTI): the player is dead, 0x28 bytes. The names of its
 * members are inferred. */
class Dead : public Behavior {
  public:
    Dead(const boost::shared_ptr<PlayerBase> &player);
    /* Also stops m_effect. */
    virtual ~Dead();
    /* False after Dead itself and while g_gameState.currentStage.isDeathDisabled is set. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* The player drops what it holds and its weapon, stops being Super or awake, and plays
     * STATE_DEAD (blend 5.0f) with the sound 0x10 on the ground or 0x11 in the air. Its input is
     * ignored until Finalize. A deadly fall (the status bit FallDead) has an effect in the stages
     * 500 and 603. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Marks the commands from 0x100 on as received, so that they have no effect, except
     * CancelBehaviorCommand (0x101), EndUseWeaponCommand (0x117), IgnoreInputCommand (0x127) and
     * ResetCommand (0x137). */
    virtual void OnCommand(CharCommand *command);
    /* Requests StageAction::Dead once, as soon as StageAction::Play runs and nothing else is
     * requested. The effect moves with the player. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect; /* of a deadly fall */
    /* 0x24 */ bool m_requested; /* Update has requested StageAction::Dead */
};
CHECK_SIZEOF(Dead, 0x28);

extern const BehaviorDesc g_deadBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
