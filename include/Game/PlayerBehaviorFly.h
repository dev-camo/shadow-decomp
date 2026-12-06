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
 * NPC fly behaviour with id 0. Its constructor stores the dynamic_pointer_cast of m_player to
 * Player::Npc::Npc at 0x1C. Member name and parameter names are inferred. */
class Fly : public Behavior {
  public:
    Fly(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fly();
    /* Returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Sets bit 0x38 of the player's bit set at 0xA8 and calls m_player->field_0x230->fn_8006CB7C
     * with 0 and 5.0f (unchecked non-null m_player and field_0x230). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Clears bit 0x38 of the player's bit set at 0xA8 (unchecked non-null m_player). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Applies acceleration from field_0xB8, updates movement flags and rotation toward velocity or
     * the NPC's target player, and sets the motion playback rate from speed (unchecked non-null
     * m_player and field_0x230; on the lower-speed branch when m_npc is non-null, fn_8007363C()
     * dereferences m_npc's pointer at 0x290, so that target state must exist while the subsequent
     * weak_ptr::lock() result is checked). */
    virtual void Update(float dt);

    /* Allocates a Fly for the player and constructs it when allocation succeeds (name inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

    /* 0x1C */ boost::shared_ptr<Npc::Npc> m_npc;
};
CHECK_SIZEOF(Fly, 0x24);

} // namespace Behavior
} // namespace Player

/* Fly's behaviour record (placeholder name, USA GUPE8P address 0x804D30A8). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804D30A8;

#endif
