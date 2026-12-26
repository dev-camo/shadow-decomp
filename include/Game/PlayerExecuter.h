#ifndef GAME_PLAYEREXECUTER_H
#define GAME_PLAYEREXECUTER_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {

/* Player::Executer (class name from RTTI, with Task as its only base): the task that runs a
 * player's behaviours, 0x50 bytes. Its constructor stores the task in the player's m_executer and
 * its destructor clears that. It holds the current behaviour and the factory that makes the
 * behaviours (Player::Shadow::ShadowBehavior for Shadow). It does not override Task's Update:
 * derived executers call UpdatePlayer from their own. The method names are placeholders, and the
 * member names are inferred. */
class Executer : public Task {
  public:
    Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Executer();

    /* Assigns factory to m_factory. */
    void SetFactory(const boost::shared_ptr<Behavior::Factory> &factory);
    /* m_factory must already be set and the id of args valid for it: the factory is called without
     * a null check (0x800A7F44-0x800A7F54), and Shadow's factory uses the id as a table index
     * without a range check. Asks m_factory for the behaviour of that id and sets m_waitTalkingTime
     * to 10. When the factory returns a behaviour and its slot 1 accepts the change (see Behavior),
     * calls slot 3 of the current behaviour (when there is one), makes the new one current, calls
     * its slot 2 and returns true; otherwise returns false and keeps the current behaviour. */
    bool ChangeBehavior(const Behavior::InitializeArgs &args);
    /* True when there is a current behaviour and its m_id is id. */
    bool IsBehavior(Behavior::Type::Id id);
    /* The update that derived executers call (see the definition). */
    void UpdatePlayer();
    /* Handles the commands sent to the player (see the definition). */
    void OnCommand(CharCommand *command);
    /* Updates the player's up vector with its rotation and matrices (m_up to m_inverseUpMatrix),
     * m_gravity and field_0x24 (see the definition). */
    void UpdateGravity();
    /* Turns the player's rotation towards a target rotation (see the definition). */
    void UpdateRotation(float dt);
    /* Counts down m_waitTalkingTime and sends a Player::WaitTalkingCommand when it runs out (see
     * the definition). */
    void UpdateWaitTalking(float dt);

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ boost::shared_ptr<Behavior::Behavior> m_behavior;
    /* 0x38 */ boost::shared_ptr<Behavior::Factory> m_factory;
    /* 0x40 */ u8 field_0x40[0x48 - 0x40];
    /* The constructor and ChangeBehavior set it to 10; UpdateWaitTalking counts it down from 20
     * between the Player::WaitTalkingCommands that it sends. */
    /* 0x48 */ float m_waitTalkingTime;
    /* UpdateWaitTalking increments it for each Player::WaitTalkingCommand that it sends. */
    /* 0x4C */ int m_waitTalkingCount;

  private:
    /* Reconstruction safeguard: the constructor stores the executer in its player's m_executer and
     * the destructor clears that, so a copy would leave the player with a dangling pointer; the
     * native copy and assignment are not recovered. */
    Executer(const Executer &);
    Executer &operator=(const Executer &);
};
CHECK_SIZEOF(Executer, 0x50);

} // namespace Player

#endif
