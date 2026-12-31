#ifndef GAME_COMMON_CHARCOMMANDMANAGERTASK_H
#define GAME_COMMON_CHARCOMMANDMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* CharCommandManagerTask (class name from RTTI, with Task as its only base): while it exists,
 * CharCommandManager accepts commands, and its Update passes them on every frame. stageInitialize
 * creates it (USA (GUPE8P) 0x80178138) right after the manager's Reset. */
class CharCommandManagerTask : public Task {
  public:
    CharCommandManagerTask(Task *parent);
    virtual ~CharCommandManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(CharCommandManagerTask, 0x28);

#endif
