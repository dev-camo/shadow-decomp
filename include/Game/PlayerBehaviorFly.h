#ifndef GAME_PLAYERBEHAVIORFLY_H
#define GAME_PLAYERBEHAVIORFLY_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Npc {
class Npc;
} // namespace Npc

namespace Behavior {

/* Player::Behavior::Fly (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * NPC fly behaviour. Its constructor stores the dynamic_pointer_cast of m_player to
 * Player::Npc::Npc at 0x1C. Member name and parameter names are inferred. */
class Fly : public Behavior {
  public:
    Fly(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fly();
    /* Returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Sets the status bit KeepRotation and calls m_player->m_motion->fn_8006CB7C with 0 and 5.0f
     * (unchecked non-null m_player and m_motion). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Clears the status bit KeepRotation (unchecked non-null m_player). */
    virtual void Finalize(Type::Id nextId);
    /* Empty override. */
    virtual void OnCommand(CharCommand *command);
    /* Applies acceleration from m_inputVector, updates movement flags and rotation toward velocity
     * or the NPC's target player, and sets the motion playback rate from speed (unchecked non-null
     * m_player and m_motion; on the lower-speed branch when m_npc is non-null, fn_8007363C()
     * dereferences m_npc's pointer at 0x290, so that target state must exist while the subsequent
     * weak_ptr::lock() result is checked). */
    virtual void Update(float dt);

    /* Allocates a Fly for the player and constructs it when allocation succeeds (name inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc;
};
CHECK_SIZEOF(Fly, 0x24);

extern const BehaviorDesc g_flyBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
