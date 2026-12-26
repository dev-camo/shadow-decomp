#ifndef GAME_PLAYERBEHAVIOROTTOTTO_H
#define GAME_PLAYERBEHAVIOROTTOTTO_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Ottotto (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player ledge-teeter ("Ottotto") behaviour (0x20 bytes). Parameter and private member names
 * are inferred. */
class Ottotto : public Behavior {
  public:
    /* Leaves m_state uninitialized; Initialize() must run before Update(). */
    Ottotto(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Ottotto();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Ottotto: sets the status bits Gravity and OnGround, plays STATE_OTTOTTO (blend 0.0f),
     * and initializes m_state = 0 (required before Update() reads it). m_player and
     * m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Ottotto: clears the status bit Gravity. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Requires Initialize() to have initialized m_state before the first call. When m_state == 0,
     * plays sound 0x15 on m_player->m_sound and increments m_state. Always calls
     * m_player->UpdatePosition() and MoveWithCollision(m_player, 0); when IsMotionEnd(m_player)
     * returns true, requests Idle via
     * m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle)) (the executer can decline,
     * leaving Ottotto active). m_player, m_player->m_sound (when m_state == 0), and
     * m_player->m_executer (when IsMotionEnd returns true) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates an Ottotto for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_state;
};
CHECK_SIZEOF(Ottotto, 0x20);

extern const BehaviorDesc g_ottottoBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
