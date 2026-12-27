#ifndef GAME_EGGBALLOONCONTROLLER_H
#define GAME_EGGBALLOONCONTROLLER_H

#include "Game/PathObject.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class GadgetCharInfo;
/* The 0x6C-byte path control that EggBalloonController::Controller owns at 0x38 (placeholder
 * name; the original class is unknown). Defined in EggBalloonController.cpp. */
class UnkPathCtrl_80274C84;

namespace EggBalloonController {

/* EggBalloonController::Controller (class name from RTTI, with Task as its only base): the task
 * that EggBalloon.cpp creates under the Manager root for its SetEggBalloon. It moves the object
 * along the paths of a route table, as BKTankController::Controller does for the BK_TANK object,
 * and passes the attack commands on to it. Behaviour and member names inferred. */
class Controller : public Task {
  public:
    /* Passing object by value is inferred from the caller's copy, which the caller destroys after
     * the call. */
    Controller(Task *parent, boost::shared_ptr<PathObject> object);
    virtual ~Controller();
    /* When fn_80169CD0 returns false, counts the wait time down by dt; when it falls below 0 it
     * becomes 0 and flag 0 is cleared. Then, by state:
     * - loading: once ResourceManager::GetLoadState returns LOAD_FINISHED for RESOURCE_STAGE_GADGET
     *   and fn_80177CF8 returns 1, initialises the object, goes on to moving, creates the path
     *   control, updates it once with the object's character info, turns the character info by
     *   s_turnStep (with its other two rotation angles cleared) and places the model;
     * - moving, while the object pointer is not null: unless flag 0 or 1 is set, updates the path
     *   control, turns the character info as above and plays the sound 0x754C on it. Then places
     *   the model and updates the object. When the path control reported the end of its path and
     *   its NextRoute returns false, the state becomes routes-ended; when the object's IsFinished
     *   returns true, it becomes finished;
     * - finished: updates the object if the pointer is not null, calls AddCount(1, 0) on the
     *   mission that fn_800740E4 returns for 2 if it exists and goes on to done;
     * - routes-ended: the same with the mission's fn_8016B270;
     * - done: updates the object if the pointer is not null. */
    virtual void Update(float dt);

    /* Calls the object's UnkSlot8 when the object pointer is not null. */
    void fn_802742D4();

    /* The command handler of m_charInfo, by command id:
     * - 0x301 (GadgetCommand::MoveStartCommand): clears the wait time and flags 0 and 1;
     * - 0x302 (GadgetCommand::MoveEndCommand): takes the command's wait time and sets flag 0 when
     *   it is above 0 and flag 1 otherwise;
     * - 9 (SwitchCommand): when the path control exists, toggles the switch word of the route
     *   that the command names (0 to 4);
     * - 6 (AccelerateCommand): when the path control exists, makes x of the command's vector its
     *   target speed; clears flag 0;
     * - 2 (SetPositionCommand): when the path control exists, selects the route x of the command's
     *   position (converted to an integer) with y as the fraction (see SetRoute); clears flag 0;
     * - 0x303 and 0x304 (GadgetCommand::AttackStartCommand and AttackEndCommand): passes the
     *   command on to the object's OnCommand when the object pointer is not null.
     * Each of the first five converts the command with dynamic_cast and does nothing when that
     * fails. */
    void OnCommand(CharCommand &command);

    enum State {
        STATE_LOADING = 0,
        STATE_MOVING = 1,
        STATE_FINISHED = 2,
        STATE_ROUTES_ENDED = 3,
        STATE_DONE = 4
    };

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<PathObject> m_object;
    /* Owned. Null after the constructor; Update creates it once the resources are loaded, and
     * the destructor destroys it. */
    /* 0x38 */ UnkPathCtrl_80274C84 *m_pathControl;
    /* 0x3C */ State m_state;
    /* 0x40 */ float m_waitTime;
    /* bit 0: stopped for the wait time; bit 1: stopped until the next MoveStartCommand */
    /* 0x44 */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(Controller, 0x48);

} // namespace EggBalloonController

#endif
