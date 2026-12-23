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
 * fn_800AF53C the handler of the player's command unit at 0x21C. Its Update runs Shadow's own
 * checks and then Player::Executer's fn_800A7D78. The method names are placeholders. */
class ShadowExecuter : public Executer {
  public:
    ShadowExecuter(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowExecuter();
    /* Calls fn_800AF480, fn_800AF3D0, fn_800AF2BC, fn_800AF224 and Player::Executer's
     * fn_800A7D78, in that order; dt is not read. */
    virtual void Update(float dt);

    /* The command handler (see the definition). */
    void fn_800AF53C(CharCommand &command);
    /* Calls slot 15 (fn_800735FC) of the player, cast to Player::Player, when bit 0x1E of its bit
     * set at 0xA8 is set and the weak pointer that its slot 17 (fn_80073604) returns has
     * expired. */
    void fn_800AF480();
    /* Unless PlayerStatus::Drive or bit 0x23 or 0x22 of the player's bit set at 0xA8 is set, calls
     * the player's effect task's fn_800A2C00 when the first word of entry 1 of the state at 0x70C
     * of UnkManager_80079808 has reached its second word, and otherwise fn_800A2BD8 when the first
     * word of entry 0 has reached its second word. */
    void fn_800AF3D0();
    /* See the definition. */
    void fn_800AF2BC();
    /* When bit 0x15 of the player's bit set at 0xA8 is set, calls the player's effect task's
     * fn_800A29E4 when the first word of entry 0 of the state at 0x70C of UnkManager_80079808 is
     * not positive or bit 0x22 is clear. */
    void fn_800AF224();

    /* fn_800AF2BC adds the float that the player's pointer at 0x60 refers to and takes 1 off when
     * it reaches 1; the constructor clears it. */
    /* 0x50 */ float field_0x50;
    /* 0x54 */ u8 field_0x54[0x58 - 0x54];
};
CHECK_SIZEOF(ShadowExecuter, 0x58);

} // namespace Shadow
} // namespace Player

extern "C" {
/* Creates a Player::Shadow::ShadowExecuter for player under parent and returns it (placeholder
 * name; the result type is inferred: its only caller, a virtual function of Player::PlayerShadow
 * (USA (GUPE8P) 0x800AD3F8), ignores it, as the executer stores itself at 0x22C of the player). */
Player::Executer *fn_800AF1D4(Task *parent, const boost::shared_ptr<Player::PlayerBase> &player);
}

#endif
