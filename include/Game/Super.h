#ifndef GAME_SUPER_H
#define GAME_SUPER_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Super (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player behaviour with id 0x22. In STATE_WAIT_LOADED each update calls fn_802EB39C, which changes
 * to STATE_ACTIVE once UnkManager_80078C88::IsLoaded returns true for entry 0xE; in STATE_ACTIVE
 * each update calls fn_802EB0C4. The fn_ and field_ names are placeholders; the other member,
 * method and parameter names and the pointer spellings are inferred. */
class Super : public Behavior {
  public:
    /* The PS2 release (SLUS-21261) keeps the state in one byte (0x5EDADC), so it is an enumeration.
     * Names inferred. */
    enum State {
        STATE_WAIT_LOADED,
        STATE_ACTIVE,
    };

    Super(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Super();
    /* Returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Calls UnkManager_80078C88::AddRef for entry 0xE, sets bits 2, 7 and 9 of the player's
     * flags at 0xA0, clears field_0x24 and field_0x28 and sets STATE_WAIT_LOADED. */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Calls UnkManager_80078C88::Release for entry 0xE and resets bits 2, 7 and 9 of the
     * player's flags at 0xA0. */
    virtual void fn_802EB454(int nextId);
    /* Sets bit 1 of the command's flags only in STATE_WAIT_LOADED. */
    virtual void fn_80072420(CharCommand *command);
    /* Runs fn_802EB39C in STATE_WAIT_LOADED and fn_802EB0C4 in STATE_ACTIVE; any other value does
     * nothing. */
    virtual void Update(float dt);

    /* Allocates a Super for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    /* Sets field_0x24 to 250 + 150 * factor, where factor is the length of the player's vector at
     * 0x18 divided by 750, replaced by 1 unless it is less than 1. */
    void fn_802EB060();
    /* The update in STATE_ACTIVE (see the definition). */
    void fn_802EB0C4(float dt);
    /* Calls fn_802EB3E0 when UnkManager_80078C88::IsLoaded returns true for entry 0xE. */
    void fn_802EB39C();
    /* Sets STATE_ACTIVE and clears m_subState. */
    void fn_802EB3E0();

    /* Sets the state. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. fn_802EB3E0, whose body is this and one more store, stays a call in
     * fn_802EB39C (USA (GUPE8P) 0x802EB3C8), which the compiler does only to a function that
     * contains a call that could be expanded as well. Which of the two stores that call makes
     * cannot be told. Revisit when a release with a copy turns up. */
    void SetState(State state) {
        m_state = state;
    }

    static const char *s_name;

    /* 0x1C */ State m_state;
    /* fn_802EB3E0 clears it; fn_802EB0C4 calls the motion's fn_8006CB7C only while it is 0 and
     * then increments it. */
    /* 0x20 */ int m_subState;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(Super, 0x2C);

} // namespace Behavior
} // namespace Player

/* Super's behaviour record, the one that entry 0x22 of the table at 0x80521CC8 (USA, GUPE8P)
 * points to (placeholder name). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_80507B50;

#endif
