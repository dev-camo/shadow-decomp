#ifndef GAME_CHARCOMMANDMANAGERTASK_H
#define GAME_CHARCOMMANDMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* CharCommandManagerTask (class name from RTTI, with Task as its only base): its constructor sets
 * bit 0 of the command manager's (UnkCharCommandManager_8009978C) flags at 0xB4, which the manager
 * needs to accept commands, its destructor clears it, and its Update passes the queued commands
 * on every frame. stageInitialize creates it (USA (GUPE8P) 0x80178138) right after calling the
 * manager's fn_801D9E4C. */
class CharCommandManagerTask : public Task {
  public:
    CharCommandManagerTask(Task *parent);
    virtual ~CharCommandManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(CharCommandManagerTask, 0x28);

#endif
