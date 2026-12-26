#ifndef GAME_PLAYERBEHAVIOROTTOTTO_H
#define GAME_PLAYERBEHAVIOROTTOTTO_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Ottotto (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player ledge-teeter ("Ottotto") behaviour with id 0x4 (0x20 bytes). Parameter and private
 * member names are inferred. */
class Ottotto : public Behavior {
  public:
    /* Leaves m_state uninitialized; Initialize() must run before Update(). */
    Ottotto(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ottotto();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Ottotto: sets the status bits Gravity and OnGround, plays motion 0xB with blend 0.0f,
     * and initializes m_state = 0 (required before Update() reads it). m_player and
     * m_player->field_0x230 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Ottotto: clears the status bit Gravity. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Requires Initialize() to have initialized m_state before the first call. When m_state == 0,
     * plays sound 0x15 on m_player->field_0x240 and increments m_state. Always calls
     * m_player->fn_80079720() and fn_8009728C(m_player, 0); when fn_800A9E1C(m_player) returns
     * true, requests behaviour 0 via m_player->field_0x22C->fn_800A7F14(InitializeArgs(0)) (the
     * executer can decline, leaving Ottotto active). m_player, m_player->field_0x240 (when
     * m_state == 0), and m_player->field_0x22C (when fn_800A9E1C returns true) must be non-null
     * (unchecked). */
    virtual void Update(float dt);

    /* Allocates an Ottotto for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_state;
};
CHECK_SIZEOF(Ottotto, 0x20);

} // namespace Behavior
} // namespace Player

/* Ottotto's behaviour record (placeholder name, USA GUPE8P address 0x804B0988). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0988;

#endif
