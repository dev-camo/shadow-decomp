#ifndef GAME_RESOURCE_RESOURCEMANAGERTASK_H
#define GAME_RESOURCE_RESOURCEMANAGERTASK_H

#include "Game/System/Task.h"
#include "layout_check.h"

/* ResourceManagerTask (class name from RTTI): the task that advances the resource manager's loads
 * every frame (ResourceManager::Update). GameSystem creates it at start-up. */
class ResourceManagerTask : public Task {
  public:
    static const char *s_name;

    /* The task also runs while the game is paused (SetUpdateWhilePaused). */
    ResourceManagerTask(Task *parent);
    virtual ~ResourceManagerTask();
    virtual void Update(float dt);
};
CHECK_SIZEOF(ResourceManagerTask, 0x28);

#endif
