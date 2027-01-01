#ifndef GAME_GADGET_BASE_ESCAPEPLANECONTROLLER_H
#define GAME_GADGET_BASE_ESCAPEPLANECONTROLLER_H

#include "Game/Path/PathObject.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class GadgetCharInfo;

namespace EscapePlaneController {

/* The 0x74-byte path-control object that EscapePlaneController::Controller owns at 0x38 (class
 * name inferred; no RTTI). Its constructor (0x8025FE00) first runs the
 * SonicteamUSA::System::PathCtrl constructor on it; the controller's destructor runs the PathCtrl
 * destructor on it and frees it. */
class PathControl;

/* EscapePlaneController::Controller (class name from RTTI, with Task as its only base): the task
 * that the ESCAPE_PLANE file creates under the Manager root for its EscapePlane::SetEscapePlane
 * (vtable 0x8054BA00). The constructor builds a character info (CreateGadgetCharInfo with
 * ID_ESCAPE_PLANE_CONTROLLER), installs OnCommand as its command handler, keeps the object at 0x30,
 * clears the pointer at 0x38 and the state at 0x3C, sets the wait time at 0x40 to 0 and clears the
 * flags at 0x44. Member, method and state names are inferred from the code in
 * EscapePlaneController.cpp; Update is the name of the Task slot it overrides. */
class Controller : public Task {
  public:
    /* Passing object by value is inferred from the caller's copy, which the caller destroys after
     * the call. */
    Controller(Task *parent, boost::shared_ptr<PathObject> object);
    virtual ~Controller();
    /* Subtracts dt from the wait time, not below 0. Then, by state:
     * - loading: once ResourceManager::GetLoadState returns LOAD_FINISHED for RESOURCE_STAGE_GADGET
     *   and IsStageInitialized returns true, initialises the object, creates the path control,
     *   updates it once, places the model and goes on to moving;
     * - moving, while the object pointer is not null and the wait time is not above 0: updates the
     *   path control unless FLAG_STOPPED is set, then places the model and updates the object.
     *   When the path control reported the end of its path and its NextRoute returns false, the
     *   state becomes ended. When the object's IsFinished returns true, the state becomes
     *   finished;
     * - finished and ended: update the object if the pointer is not null, add one to the count of
     *   the dark mission (finished) or let it fail (ended) if there is one, and go on to done;
     * - done: updates the object if the pointer is not null. */
    virtual void Update(float dt);

    /* Calls the object's Resume when the object pointer is not null, then sets the state to
     * moving (behaviour from its body; name inferred from OnSkyStageResume). */
    void Resume();

    /* The command handler of m_charInfo, by command id: 0x301 (MoveStartCommand) clears the wait
     * time and FLAG_STOPPED; 0x302 (MoveEndCommand) takes the command's wait time and sets
     * FLAG_STOPPED when it is <= 0; 9 (SwitchCommand) switches the route it names (0 to 10) to its
     * other path while the path control exists; 6 (AccelerateCommand) makes x of its vector the
     * path control's target speed and clears FLAG_STOPPED; 2 (SetPositionCommand) passes x
     * (converted to an integer) and y of its position to the path control's SetRoute and clears
     * FLAG_STOPPED. Each case converts the command with dynamic_cast and does nothing when that
     * fails. */
    void OnCommand(CharCommand &command);

    enum State {
        STATE_LOADING = 0,
        STATE_MOVING = 1,
        STATE_FINISHED = 2,
        STATE_ENDED = 3,
        STATE_DONE = 4
    };

    /* Bit indices in m_flags (name inferred from Update and OnCommand). */
    enum Flag { FLAG_STOPPED = 0 };

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<PathObject> m_object;
    /* Owned: Update creates it, the destructor deletes it. */
    /* 0x38 */ PathControl *m_pathControl;
    /* 0x3C */ State m_state;
    /* 0x40 */ float m_waitTime;
    /* 0x44 */ BitSet32 m_flags; /* FLAG_STOPPED: Update does not advance m_pathControl */

  private:
    /* Copying is unrecovered: an implicit copy would duplicate the owned pointer at 0x38 and the
     * task links (declared only, as in C++03). */
    Controller(const Controller &);
    Controller &operator=(const Controller &);
};
CHECK_SIZEOF(Controller, 0x48);

} // namespace EscapePlaneController

#endif
