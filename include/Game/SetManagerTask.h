#ifndef GAME_SETMANAGERTASK_H
#define GAME_SETMANAGERTASK_H

#include "Game/Task.h"

/* SetManagerTask (class name from RTTI): the task that updates the set object manager each frame
 * (fn_800CB594 on fn_800C9B84's manager). The code at 0x80178070 in USA (GUPE8P) creates it. */
class SetManagerTask : public Task {
  public:
    SetManagerTask(Task *parent);
    virtual ~SetManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};

#endif
