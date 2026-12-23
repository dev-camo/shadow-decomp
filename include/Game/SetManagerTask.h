#ifndef GAME_SETMANAGERTASK_H
#define GAME_SETMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* SetManagerTask (class name from RTTI, with Task as its only base): the task that updates the set
 * object manager each frame (fn_800CB594 on UnkOwnerManager_800C9B84). stageInitialize creates it
 * under task level 6 when a stage starts. */
class SetManagerTask : public Task {
  public:
    SetManagerTask(Task *parent);
    virtual ~SetManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
/* The code at 0x80178070 allocates 0x28 bytes for it. */
CHECK_SIZEOF(SetManagerTask, 0x28);

#endif
