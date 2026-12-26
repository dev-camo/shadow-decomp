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

/* Player::Behavior::Dead (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player dead behaviour with id 0x1F (0x28 bytes). Parameter and private member names are
 * inferred. */
class Dead : public Behavior {
  public:
    /* Leaves m_requested uninitialized; Initialize() must run before Update(). */
    Dead(const boost::shared_ptr<PlayerBase> &player);
    /* Stops m_effect (via RequestStop) if not expired. */
    virtual ~Dead();
    /* Returns false if previousId == 0x1F or g_gameState.currentStage.isDeathDisabled is non-zero;
     * otherwise returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Dead: notifies player/weapon/effect, sets the status bits Gravity and Dead, plays
     * motion 0x2A and sound 0x10 (OnGround) or 0x11, optionally starts stage-specific effect
     * 0x272/0x276 when FallDead is set, and clears m_requested (required before Update() reads it).
     * m_player, m_player->m_motion, m_player->m_effect (when Super, or FallDead in a matching
     * stage, is set), and m_player->m_sound must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Dead: clears the status bits Gravity, Dead and FallDead and calls
     * PlayerBase::EndIgnoreInput. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Marks the command as received for m_type >= 0x100 except 0x101, 0x117, 0x127, 0x137
     * (and 0x15 in the switch). command must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Requires Initialize() to have initialized m_requested to false before the first call. While
     * m_requested is false, dereferences UnkManager_80074470::Instance() without a null check; when
     * its running action is StageAction::Play and none is requested, sets m_requested = true before
     * calling fn_80175EEC(StageAction::Dead, false), making at most a single attempt per entry
     * (even if fn_80175EEC declines the request when StageAction::Dead is blocked or the manager is
     * locked). Always updates player lock/flags and syncs m_effect base position if active.
     * m_player must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Dead for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x24 */ bool m_requested;
};
CHECK_SIZEOF(Dead, 0x28);

} // namespace Behavior
} // namespace Player

/* Dead's behaviour record (placeholder name, USA GUPE8P address 0x804AFB10). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFB10;

#endif
