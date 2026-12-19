#ifndef GAME_SETMANAGERTASK_H
#define GAME_SETMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* SetManagerTask (class name from RTTI, with Task as its only base): fn_80178020 creates it under
 * task level 9 when a stage starts. Only the constructor is declared; it calls fn_801DDDD4 after
 * setting up the task. */
class SetManagerTask : public Task {
  public:
    SetManagerTask(Task *parent);
};

#endif
