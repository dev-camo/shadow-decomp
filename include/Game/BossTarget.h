#ifndef GAME_BOSSTARGET_H
#define GAME_BOSSTARGET_H

#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/UnkPtrList_80028B30.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;
/* The task's object (placeholder name after its constructor). The boss control units walk its
 * target list through BossVarParam::field_0x64. */
class UnkBossTargetImpl_8017B218 {
  public:
    UnkBossTargetImpl_8017B218(BossVarParam *param);
    ~UnkBossTargetImpl_8017B218();
    void Update(float arg);

    /* 0x00 */ UnkPtrList_80028B30<Target> m_targets;
    /* 0x10 */ BossVarParam *m_param;
};
CHECK_SIZEOF(UnkBossTargetImpl_8017B218, 0x14);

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
