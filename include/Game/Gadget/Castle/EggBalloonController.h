#ifndef GAME_GADGET_CASTLE_EGGBALLOONCONTROLLER_H
#define GAME_GADGET_CASTLE_EGGBALLOONCONTROLLER_H

#include "Game/Path/PathObject.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class GadgetCharInfo;

namespace EggBalloonController {

/* The 0x6C-byte path-control object that EggBalloonController::Controller owns at 0x38 (class name
 * inferred; no RTTI). Defined in EggBalloonController.cpp. */
class PathControl;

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
    /* When GadgetUtility::IsEventAction returns false, counts the wait time down by dt; when it
     * falls below 0 it becomes 0 and FLAG_WAITING is cleared. Then, by state:
     * - loading: once ResourceManager::GetLoadState returns LOAD_FINISHED for RESOURCE_STAGE_GADGET
     *   and IsStageInitialized returns true, initialises the object, goes on to moving, creates the
     *   path control, updates it once with the object's character info, turns the character info by
     *   s_turnStep (with its other two rotation angles cleared) and places the model;
     * - moving, while the object pointer is not null: unless FLAG_WAITING or FLAG_STOPPED is set,
     *   updates the path control, turns the character info as above and plays SE_Z5076_EBENGINE on
     *   it. Then places the model and updates the object. When the path control reported the end of
     *   its path and its NextRoute returns false, the state becomes routes-ended; when the object's
     *   IsFinished returns true, it becomes finished;
     * - finished: updates the object if the pointer is not null, adds one to the count of the hero
     *   mission if there is one and goes on to done;
     * - routes-ended: the same, but the hero mission fails (Mission::Fail);
     * - done: updates the object if the pointer is not null. */
    virtual void Update(float dt);

    /* Calls the object's Resume when the object pointer is not null (name inferred from
     * OnJungleStageResume). */
    void Resume();

    /* The command handler of m_charInfo:
     * - GadgetCommand::MoveStartCommand: clears the wait time, FLAG_WAITING and FLAG_STOPPED;
     * - GadgetCommand::MoveEndCommand: takes the command's wait time and sets FLAG_WAITING when it
     *   is above 0 and FLAG_STOPPED otherwise;
     * - SwitchCommand: when the path control exists, switches the route that the command names (0
     *   to 4) to its other path;
     * - AccelerateCommand: when the path control exists, makes x of the command's vector its target
     *   speed; clears FLAG_WAITING;
     * - SetPositionCommand: when the path control exists, selects the route x of the command's
     *   position (converted to an integer) with y as the fraction (see SetRoute); clears
     *   FLAG_WAITING;
     * - GadgetCommand::AttackStartCommand and AttackEndCommand: passes the command on to the
     *   object's OnCommand when the object pointer is not null.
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

    /* Bit indices in m_flags (names inferred from Update and OnCommand). */
    enum Flag {
        FLAG_WAITING = 0, /* stopped for m_waitTime */
        FLAG_STOPPED = 1  /* stopped until the next MoveStartCommand */
    };

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<PathObject> m_object;
    /* Owned. Null after the constructor; Update creates it once the resources are loaded, and
     * the destructor destroys it. */
    /* 0x38 */ PathControl *m_pathControl;
    /* 0x3C */ State m_state;
    /* 0x40 */ float m_waitTime;
    /* 0x44 */ BitSet32 m_flags; /* Flag bits (FLAG_WAITING, FLAG_STOPPED) */
};
CHECK_SIZEOF(Controller, 0x48);

} // namespace EggBalloonController

#endif
