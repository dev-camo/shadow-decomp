#ifndef GAME_BOSSRENDER_H
#define GAME_BOSSRENDER_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;
/* The task's object, defined in the task's file (placeholder name after its constructor). */
class UnkBossRenderImpl_8017AB18;

/* BossRender (class name from RTTI, with Task as its only base): a task that BossCtrl's object
 * creates for a boss and keeps in BossVarParam::field_0x34 (0x8017A1C4). Its object clones the
 * boss's clump into the world, sets its frame from the boss's character info while the boss has
 * no motion and fades it in and out (behaviour inferred). */
class BossRender : public Task {
  public:
    BossRender(Task *parent, BossVarParam *param);
    virtual ~BossRender();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossRenderImpl_8017AB18> m_impl;
};
CHECK_SIZEOF(BossRender, 0x30);

#endif
