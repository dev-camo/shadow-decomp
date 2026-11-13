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
 * destructor and fn_8009EBEC pass on to the state. The constructor stores the task in the word at
 * 0x224 of the player and the destructor clears that word. Method names other than Update are
 * placeholders. */
class Controller : public Task {
  public:
    Controller(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Controller();
    virtual void Update(float dt);

    /* Returns the state's handle. */
    UnkHandle_800ABCE8 *fn_8009EB50();
    /* Returns the state's fn_8009F234: true when the player has a weapon (the word at 0x238)
     * whose UnkSlot6 returns 1, 2, 3, 4 or 6. */
    bool fn_8009EB80();
    /* Returns the state's fn_8009F398, which replaces the current control with the one that the
     * factory makes for the id of args and returns 1. The result type is inferred: none of the 30
     * calls uses it. */
    bool fn_8009EBA4(const Control::InitializeArgs &args);
    /* Gives the state the factory that makes the controls. */
    void fn_8009EBC8(const boost::shared_ptr<Control::Factory> &factory);
    /* Passes each of the task's children to fn_80077360. */
    void fn_8009EBEC();

    /* 0x28 */ boost::scoped_ptr<ControllerImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Controller, 0x30);

} // namespace Player

extern "C" {
/* Sets bit 0 of the flags (0x4) of task when it is a "@unnamed@PlayerActingInput_cpp@::
 * AccelerateInput" (a dynamic cast; behaviour from its body). */
void fn_80077360(Task *task);
}

#endif
