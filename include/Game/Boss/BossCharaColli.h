#ifndef GAME_BOSS_BOSSCHARACOLLI_H
#define GAME_BOSS_BOSSCHARACOLLI_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;

/* BossCharaColli (RTTI name, task name "CharaColli"). BossCtrl::Impl creates this task (0x8017A170)
 * to manage the boss's collision objects and push the boss out of the level geometry.
 * BossCharaColliImpl.h defines Impl (nested name inferred). */
class BossCharaColli : public Task {
  public:
    class Impl;

    BossCharaColli(Task *parent, BossVarParam *param);
    virtual ~BossCharaColli();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossCharaColli, 0x30);

#endif
