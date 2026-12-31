#ifndef GAME_COMMON_DELTAMORPHANIMMANAGERTASK_H
#define GAME_COMMON_DELTAMORPHANIMMANAGERTASK_H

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

/* Creates DeltaMorphAnimManagerTask under the System root; InitializeGame calls it (name
 * inferred). */
void CreateDeltaMorphAnimManagerTask();

#endif
