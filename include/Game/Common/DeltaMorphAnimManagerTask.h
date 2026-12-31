#ifndef GAME_COMMON_DELTAMORPHANIMMANAGERTASK_H
#define GAME_COMMON_DELTAMORPHANIMMANAGERTASK_H

#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* DeltaMorphAnimManagerTask (class name from RTTI, base Task): the task whose Update passes the
 * frame time to the registered clumps through DeltaMorphAnimManager::Update.
 * CreateDeltaMorphAnimManagerTask creates it. */
class DeltaMorphAnimManagerTask : public Task {
  public:
    DeltaMorphAnimManagerTask(Task *parent) : Task(parent) {
        m_name = s_name;
    }
    virtual ~DeltaMorphAnimManagerTask();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(DeltaMorphAnimManagerTask, 0x28);

/* The object that the singleton accessor at USA 0x801E60C4 constructs in place on first use
 * (placeholder name; it has no members). Its constructor (0x801DDE9C) clears the 0x34 bytes at
 * lbl_80583860 in DeltaMorphAnimManagerTask.cpp. */
class UnkObject_801DDE9C : public Sonicteam::System::Singleton<UnkObject_801DDE9C> {
  public:
    UnkObject_801DDE9C();
};

/* Creates DeltaMorphAnimManagerTask under the System root; InitializeGame calls it (name
 * inferred). */
void CreateDeltaMorphAnimManagerTask();

#endif
