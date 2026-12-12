#ifndef GAME_RESOURCEMANAGERTASK_H
#define GAME_RESOURCEMANAGERTASK_H

#include "Game/Task.h"
#include "layout_check.h"

/* ResourceManagerTask (class name from RTTI): the task that advances the resource manager's loads
 * every frame (UnkResourceManager_800122D4::Update). GameSystem creates it at start-up. */
class ResourceManagerTask : public Task {
  public:
    static const char *s_name;

    /* Sets flag 0x100 in m_flags (meaning unknown). */
    ResourceManagerTask(Task *parent);
    virtual ~ResourceManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ResourceManagerTask, 0x28);

#endif
