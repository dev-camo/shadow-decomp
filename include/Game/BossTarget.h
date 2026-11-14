#ifndef GAME_BOSSTARGET_H
#define GAME_BOSSTARGET_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

class BossVarParam;
/* The task's object, defined in the task's file (placeholder name after its constructor). */
class UnkBossTargetImpl_8017B218;

/* BossTarget (class name from RTTI, with Task as its only base): a task that BossCtrl's object
 * creates for a boss (0x8017A18C). Its object creates a Target for each entry of the list at
 * UnkBossParamTable::field_0x18 and moves them with the boss's motion (behaviour inferred). */
class BossTarget : public Task {
  public:
    BossTarget(Task *parent, BossVarParam *param);
    virtual ~BossTarget();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossTargetImpl_8017B218> m_impl;
};
CHECK_SIZEOF(BossTarget, 0x30);

#endif
