#ifndef GAME_SUPER_H
#define GAME_SUPER_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Super (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player behaviour with id 0x22. In STATE_WAIT_LOADED each update calls UpdateWaitLoaded, which
 * changes to STATE_ACTIVE once CharacterResourceManager::IsLoaded returns true for
 * KIND_SUPER_SHADOW; in STATE_ACTIVE each update calls UpdateActive. The fn_ and field_ names are
 * placeholders; the other member, method and parameter names and the pointer spellings are
 * inferred. */
class Super : public Behavior {
  public:
    /* The PS2 release (SLUS-21261) keeps the state in one byte (0x5EDADC), so it is an enumeration.
     * Names inferred. */
    enum State { STATE_WAIT_LOADED, STATE_ACTIVE };

    Super(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Super();
    /* Returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Calls CharacterResourceManager::AddRef for KIND_SUPER_SHADOW, sets the abilities
     * HomingAttack, UseWeapon and WaitTalking, clears m_accel and field_0x28 and sets
     * STATE_WAIT_LOADED. */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Calls CharacterResourceManager::Release for KIND_SUPER_SHADOW and resets the abilities
     * HomingAttack, UseWeapon and WaitTalking. */
    virtual void fn_802EB454(int nextId);
    /* Marks the command as received only in STATE_WAIT_LOADED. */
    virtual void fn_80072420(CharCommand *command);
    /* Runs UpdateWaitLoaded in STATE_WAIT_LOADED and UpdateActive in STATE_ACTIVE; any other value
     * does nothing. */
    virtual void Update(float dt);

    /* Allocates a Super for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

    /* Sets m_accel to 250 + 150 * factor, where factor is the length of the player's vector at
     * 0x18 divided by 750, replaced by 1 unless it is less than 1. */
    void UpdateAccel();
    /* The update in STATE_ACTIVE (see the definition). */
    void UpdateActive(float dt);
    /* Calls EnterActive when CharacterResourceManager::IsLoaded returns true for
     * KIND_SUPER_SHADOW. */
    void UpdateWaitLoaded();
    /* Sets STATE_ACTIVE and clears m_subState. */
    void EnterActive();

    /* Sets the state. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. EnterActive, whose body is this and one more store, stays a call in
     * UpdateWaitLoaded (USA (GUPE8P) 0x802EB3C8), which the compiler does only to a function that
     * contains a call that could be expanded as well. Which of the two stores that call makes
     * cannot be told. Revisit when a release with a copy turns up. */
    void SetState(State state) {
        m_state = state;
    }

    static const char *s_name;

    /* 0x1C */ State m_state;
    /* EnterActive clears it; UpdateActive calls the motion's fn_8006CB7C only while it is 0 and
     * then increments it. */
    /* 0x20 */ int m_subState;
    /* 0x24 */ float m_accel;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(Super, 0x2C);

} // namespace Behavior
} // namespace Player

/* Super's behaviour record, the one that entry 0x22 of the table at 0x80521CC8 (USA, GUPE8P)
 * points to (placeholder name). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_80507B50;

#endif
