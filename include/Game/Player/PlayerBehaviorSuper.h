#ifndef GAME_PLAYER_PLAYERBEHAVIORSUPER_H
#define GAME_PLAYER_PLAYERBEHAVIORSUPER_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::Super (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player behaviour. In STATE_WAIT_LOADED each update calls UpdateWaitLoaded, which changes to
 * STATE_ACTIVE once CharacterResourceManager::IsLoaded returns true for KIND_SUPER_SHADOW; in
 * STATE_ACTIVE each update calls UpdateActive. The member, method and parameter names and the
 * pointer spellings are inferred. */
class Super : public Behavior {
  public:
    /* The PS2 release (SLUS-21261) keeps the state in one byte (0x5EDADC), so it is an enumeration.
     * Names inferred. */
    enum State { STATE_WAIT_LOADED, STATE_ACTIVE };

    Super(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Super();
    /* Returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Calls CharacterResourceManager::AddRef for KIND_SUPER_SHADOW, sets the abilities
     * HomingAttack, UseWeapon and WaitTalking, clears m_accel and m_turnRate and sets
     * STATE_WAIT_LOADED. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Calls CharacterResourceManager::Release for KIND_SUPER_SHADOW and resets the abilities
     * HomingAttack, UseWeapon and WaitTalking. */
    virtual void Finalize(Type::Id nextId);
    /* Marks the command as received only in STATE_WAIT_LOADED. */
    virtual void OnCommand(CharCommand *command);
    /* Runs UpdateWaitLoaded in STATE_WAIT_LOADED and UpdateActive in STATE_ACTIVE; any other value
     * does nothing. */
    virtual void Update(float dt);

    /* Allocates a Super for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    /* Sets m_accel to 250 + 150 * factor, where factor is the length of the player's velocity
     * divided by 750, replaced by 1 unless it is less than 1. */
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
    /* EnterActive clears it; UpdateActive calls the motion's SetMotion only while it is 0 and then
     * increments it. */
    /* 0x20 */ int m_subState;
    /* 0x24 */ float m_accel;
    /* Multiplied by dt and passed as the rate to TurnToDirection (15 while ParallelMove is set) or
     * TurnToMoveDirection (4 at speeds up to 150, 2 above 300, linear in between). */
    /* 0x28 */ float m_turnRate;
};
CHECK_SIZEOF(Super, 0x2C);

extern const BehaviorDesc g_superBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
