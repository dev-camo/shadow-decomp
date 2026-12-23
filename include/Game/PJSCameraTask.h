#ifndef GAME_PJSCAMERATASK_H
#define GAME_PJSCAMERATASK_H

#include "Game/Task.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraPreTask and PJSCamera::PJSCameraPostTask (class names from RTTI): the two
 * tasks that the task group's fn_801D0940 creates. */
class PJSCameraPreTask : public Task {
  public:
    PJSCameraPreTask(Task *parent);
    /* Clears the task group's field_0x0 when it is not null. */
    virtual ~PJSCameraPreTask();
    /* Does nothing. */
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(PJSCameraPreTask, 0x28);

class PJSCameraPostTask : public Task {
  public:
    PJSCameraPostTask(Task *parent);
    /* Clears the task group's field_0x4 when it is not null, then clears its field_0x8 and stops
     * the shake of camera unit 0. */
    virtual ~PJSCameraPostTask();
    /* Updates the camera manager. */
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(PJSCameraPostTask, 0x28);

} // namespace PJSCamera

#endif
