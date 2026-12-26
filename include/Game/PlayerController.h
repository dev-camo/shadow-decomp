#ifndef GAME_PLAYERCONTROLLER_H
#define GAME_PLAYERCONTROLLER_H

#include "Game/PlayerBase.h"
#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct UnkHandle_800ABCE8;

namespace Player {

namespace Control {
class Factory;
class InitializeArgs;
} // namespace Control

class ControllerImpl;

/* Player::Controller (class name from RTTI, with Task as its only base): the task that runs the
 * player's current control, 0x30 bytes. Its state is a ControllerImpl (see
 * Game/PlayerController.cpp) that it owns, and its functions other than the constructor, the
 * destructor and CancelActing pass on to the state. The constructor stores the task in the player's
 * m_controller and the destructor clears it. Method names other than Update are placeholders. */
class Controller : public Task {
  public:
    Controller(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Controller();
    virtual void Update(float dt);

    /* Returns the state's handle. */
    UnkHandle_800ABCE8 *GetPathHandle();
    /* Returns the state's HasShootingWeapon: true when the player has a weapon (m_weapon) whose
     * UnkSlot6 returns 1, 2, 3, 4 or 6. */
    bool HasShootingWeapon();
    /* Returns the state's ChangeControl, which replaces the current control with the one that the
     * factory makes for the id of args and returns 1. The result type is inferred: none of the 30
     * calls uses it. */
    bool ChangeControl(const Control::InitializeArgs &args);
    /* Gives the state the factory that makes the controls. */
    void SetFactory(const boost::shared_ptr<Control::Factory> &factory);
    /* Passes each of the task's children to fn_80077360. */
    void CancelActing();

    /* 0x28 */ boost::scoped_ptr<ControllerImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Controller, 0x30);

} // namespace Player

#endif
