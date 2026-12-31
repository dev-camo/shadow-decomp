#ifndef GAME_SET_SETMANAGERTASK_H
#define GAME_SET_SETMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* SetManagerTask (class name from RTTI, with Task as its only base): the task that calls
 * SetManager::Update in every frame. stageInitialize creates it under task level 6 when a stage
 * starts. */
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
