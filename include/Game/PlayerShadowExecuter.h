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

/* Player::Shadow::ShadowExecuter (class name from RTTI): Shadow's executer, 0x58 bytes. Its
 * constructor makes OnCommand the handler of the player's command unit. The names of the functions
 * are inferred. */
class ShadowExecuter : public Executer {
  public:
    ShadowExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowExecuter();
    /* Runs the four functions below, then the player's frame (UpdatePlayer). dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void OnCommand(CharCommand &command);
    /* Clears the held object when the status bit HoldObject is set but the object no longer
     * exists. */
    void UpdateHeldObject();
    /* Starts the awakening of the gauge that is full, the dark one first (fn_800A2C00 and
     * fn_800A2BD8 of the player's effect task), unless the status bit Drive, DarkAwake or HeroAwake
     * is set. */
    void UpdateAwake();
    /* Takes the rings that Super costs (see the definition). */
    void UpdateSuper();
    /* Ends the slow time (fn_800A29E4 of the player's effect task) when the hero gauge is empty or
     * the status bit HeroAwake is no longer set. */
    void UpdateSlow();

    /* The time in seconds since UpdateSuper last took a ring. */
    /* 0x50 */ float m_superTime;
    /* 0x54 */ u8 field_0x54[0x58 - 0x54];
};
CHECK_SIZEOF(ShadowExecuter, 0x58);

/* Creates a Player::Shadow::ShadowExecuter for player under parent and returns it (name and result
 * type inferred: the only caller, PlayerShadow::Initialize, ignores the result, as the executer
 * stores itself in the player's m_executer). */
Executer *CreateExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player);

} // namespace Shadow
} // namespace Player

#endif
