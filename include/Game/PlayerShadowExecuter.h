#ifndef GAME_PLAYERSHADOWEXECUTER_H
#define GAME_PLAYERSHADOWEXECUTER_H

#include "Game/PlayerBase.h"
#include "Game/PlayerExecuter.h"
#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Shadow {

/* Player::Shadow::ShadowExecuter (class name from RTTI, with Task and Player::Executer as its
 * bases): Shadow's executer, 0x58 bytes. Its constructor names the task "ShadowExecuter" and makes
 * OnCommand the handler of the player's command unit (m_commandUnit). Its Update runs Shadow's own
 * checks and then Player::Executer's UpdatePlayer. The method names are placeholders. */
class ShadowExecuter : public Executer {
  public:
    ShadowExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowExecuter();
    /* Calls UpdateHeldObject, UpdateAwake, UpdateSuper, UpdateSlow and Player::Executer's
     * Executer::UpdatePlayer, in that order; dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void OnCommand(CharCommand &command);
    /* Calls slot 15 (PlayerBase::ClearHeldObject) of the player, cast to Player::Player, when its
     * status bit HoldObject is set and the weak pointer that its slot 17
     * (PlayerBase::GetHeldObject) returns has expired. */
    void UpdateHeldObject();
    /* Unless the status bit Drive, DarkAwake or HeroAwake is set, calls the player's effect task's
     * fn_800A2C00 when the dark gauge is full, and otherwise fn_800A2BD8 when the hero gauge is. */
    void UpdateAwake();
    /* See the definition. */
    void UpdateSuper();
    /* When the status bit Slow is set, calls the player's effect task's fn_800A29E4 when the hero
     * gauge is empty or HeroAwake is clear. */
    void UpdateSlow();

    /* UpdateSuper adds the float that the player's pointer at 0x60 refers to and takes 1 off when
     * it reaches 1; the constructor clears it. */
    /* 0x50 */ float m_superTime;
    /* 0x54 */ u8 field_0x54[0x58 - 0x54];
};
CHECK_SIZEOF(ShadowExecuter, 0x58);

/* Creates a Player::Shadow::ShadowExecuter for player under parent and returns it (placeholder
 * name; the result type is inferred: its only caller, a virtual function of Player::PlayerShadow
 * (USA (GUPE8P) 0x800AD3F8), ignores it, as the executer stores itself in the player's
 * m_executer). */
Executer *CreateExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player);

} // namespace Shadow
} // namespace Player

#endif
