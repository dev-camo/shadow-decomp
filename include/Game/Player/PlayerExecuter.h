#ifndef GAME_PLAYER_PLAYEREXECUTER_H
#define GAME_PLAYER_PLAYEREXECUTER_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {

/* Player::Executer (class name from RTTI): the task that runs a player's behaviours, 0x50 bytes. It
 * is the player's m_executer from its construction to its destruction. It holds the current
 * behaviour and the factory that makes the behaviours. The derived executers override Task's Update
 * and call UpdatePlayer there. The names of the members and functions are inferred. */
class Executer : public Task {
  public:
    Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Executer();

    /* Sets the factory that makes the behaviours. */
    void SetFactory(const boost::shared_ptr<Behavior::Factory> &factory);
    /* Changes to the behaviour that the factory makes for the id of args, when it makes one and
     * that accepts the change (CanInitialize): ends the current behaviour, starts the new one and
     * returns true. Otherwise keeps the current one and returns false. There has to be a factory
     * (unchecked). */
    bool ChangeBehavior(const Behavior::InitializeArgs &args);
    /* Returns the current behaviour; it is null before the first ChangeBehavior. */
    boost::shared_ptr<Behavior::Behavior> GetBehavior() const {
        return m_behavior;
    }
    /* True when the current behaviour is the one with this id. */
    bool IsBehavior(Behavior::Type::Id id);
    /* Runs one frame of the player (see the definition). */
    void UpdatePlayer();
    /* Handles a command that was sent to the player and that its behaviour has left (see the
     * definition). */
    void OnCommand(CharCommand *command);
    /* Updates the player's up vector and gravity (see the definition). */
    void UpdateGravity();
    /* Turns the player upright (see the definition). */
    void UpdateRotation(float dt);
    /* Lets the player say something when it has stood idle for a while (see the definition). */
    void UpdateWaitTalking(float dt);

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ boost::shared_ptr<Behavior::Behavior> m_behavior;
    /* 0x38 */ boost::shared_ptr<Behavior::Factory> m_factory;
    /* 0x40 */ u8 field_0x40[0x48 - 0x40];
    /* The time in seconds until UpdateWaitTalking sends the next WaitTalkingCommand. The
     * constructor and ChangeBehavior set it to 10, input and each command set it to 20. */
    /* 0x48 */ float m_waitTalkingTime;
    /* How many WaitTalkingCommands were sent. Nothing reads it. */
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
