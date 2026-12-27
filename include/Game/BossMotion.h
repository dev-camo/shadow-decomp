#ifndef GAME_BOSSMOTION_H
#define GAME_BOSSMOTION_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;
/* The task's object, defined in the task's file (placeholder name after its constructor). */
class UnkBossMotionImpl_8017A66C;

/* BossMotion (class name from RTTI, with Task as its only base): a task that BossCtrl's object
 * creates for a boss (0x8017A154). Its object creates the boss's motion (BossVarParam::field_0x3C)
 * and updates it each frame from the boss's character info and back (behaviour inferred). */
class BossMotion : public Task {
  public:
    BossMotion(Task *parent, BossVarParam *param);
    virtual ~BossMotion();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossMotionImpl_8017A66C> m_impl;
};
CHECK_SIZEOF(BossMotion, 0x30);

#endif
