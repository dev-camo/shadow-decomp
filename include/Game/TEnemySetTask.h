#ifndef GAME_TENEMYSETTASK_H
#define GAME_TENEMYSETTASK_H

#include "Game/Task.h"
#include "Game/EnemyReferer.h"
#include "layout_check.h"

class SetAdapter;

/* Original RTTI name. The task that runs a placed enemy; it replaces both Task slots. */
class TEnemySetTask : public virtual EnemyReferer, public Task {
  public:
    TEnemySetTask(Task *parent, SetAdapter *owner);
    virtual ~TEnemySetTask();
    virtual void Update(float dt);

    /* 0x2C */ SetAdapter *m_owner;
};
CHECK_SIZEOF(TEnemySetTask, 0x38);

#endif
