#ifndef GAME_CAMERA_PJSCAMERATASK_H
#define GAME_CAMERA_PJSCAMERATASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

namespace PJSCamera {

/* The two tasks of PJSCameraSystem (class names from RTTI). The first one has nothing to do itself.
 * The second one updates the camera manager. */
class PJSCameraPreTask : public Task {
  public:
    PJSCameraPreTask(Task *parent);
    /* Clears PJSCameraSystem's pointer to the task. */
    virtual ~PJSCameraPreTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(PJSCameraPreTask, 0x28);

class PJSCameraPostTask : public Task {
  public:
    PJSCameraPostTask(Task *parent);
    /* Clears PJSCameraSystem's pointer to the task, so that CreateTasks can create new ones, and
     * stops the shake of camera unit 0. */
    virtual ~PJSCameraPostTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(PJSCameraPostTask, 0x28);

} // namespace PJSCamera

#endif
