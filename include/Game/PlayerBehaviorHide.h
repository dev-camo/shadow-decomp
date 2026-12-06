#ifndef GAME_PLAYERBEHAVIORHIDE_H
#define GAME_PLAYERBEHAVIORHIDE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Hide (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player/NPC hide behaviour with id 0x23. Parameter names are inferred. */
class Hide : public Behavior {
  public:
    Hide(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Hide();
    /* Returns true when previousId is not 0x23 (Hide's own id). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Sets bits 0x27 and 0x43 of the player's bit set at 0xA8 (unchecked non-null m_player). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Clears bits 0x27 and 0x43 of the player's bit set at 0xA8 (unchecked non-null m_player). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Empty override. */
    virtual void Update(float dt);

    /* Allocates a Hide for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;
};
CHECK_SIZEOF(Hide, 0x1C);

} // namespace Behavior
} // namespace Player

/* Hide's behaviour record (placeholder name, USA GUPE8P address 0x804D30E8). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804D30E8;

#endif
