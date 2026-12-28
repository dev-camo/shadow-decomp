#ifndef GAME_BOSSCHARACOLLI_H
#define GAME_BOSSCHARACOLLI_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;
/* The task's object, defined in Game/UnkBossCharaColliImpl_8017956C.h (placeholder name after its
 * constructor). */
class UnkBossCharaColliImpl_8017956C;

/* BossCharaColli (class name from RTTI, with Task as its only base; task name "CharaColli"): a task
 * that BossCtrl's object creates for a boss (0x8017A170). Its object creates the boss's collision
 * probes from the records of UnkBossParamTable::collisions and, each frame, updates their attack
 * settings and pushes the boss out of what the sphere of UnkBossParamTable::pushSphere touches
 * (behaviour inferred). */
class BossCharaColli : public Task {
  public:
    BossCharaColli(Task *parent, BossVarParam *param);
    virtual ~BossCharaColli();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossCharaColliImpl_8017956C> m_impl;
};
CHECK_SIZEOF(BossCharaColli, 0x30);

#endif
