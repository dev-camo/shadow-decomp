#ifndef GAME_PLAYER_PLAYERCONTROLLER_H
#define GAME_PLAYER_PLAYERCONTROLLER_H

#include "Game/Player/PlayerBase.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

namespace Control {
class Factory;
class InitializeArgs;
} // namespace Control

class ControllerImpl;
class Path;

/* Player::Controller (class name from RTTI): the task that runs the player's current control, 0x30
 * bytes. It is the player's m_controller from its construction to its destruction. What it holds is
 * in a ControllerImpl (PlayerController.cpp), and most of its functions pass on to that. The
 * names of the functions are inferred. */
class Controller : public Task {
  public:
    Controller(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Controller();
    virtual void Update(float dt);

    /* The path that the player touches (see ControllerImpl::SearchPath). */
    Path *GetPath();
    /* True when the player has a weapon of any type but Stick. */
    bool HasShootingWeapon();
    /* Ends the current control and starts the one that the factory makes for the id of args. When
     * it makes none, the player has no control afterwards. Always returns true, and no caller uses
     * the result (its type is inferred). */
    bool ChangeControl(const Control::InitializeArgs &args);
    /* Sets the factory that makes the controls. */
    void SetFactory(const boost::shared_ptr<Control::Factory> &factory);
    /* Ends the AccelerateInput tasks below this one, which ActingAccelerateCommand starts (see
     * PlayerActingInput.h). */
    void CancelActing();

    /* 0x28 */ boost::scoped_ptr<ControllerImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Controller, 0x30);

} // namespace Player

#endif
