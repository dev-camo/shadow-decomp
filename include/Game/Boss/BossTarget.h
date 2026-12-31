#ifndef GAME_BOSS_BOSSTARGET_H
#define GAME_BOSS_BOSSTARGET_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;

/* BossTarget (RTTI name). BossCtrl::Impl creates this task (0x8017A18C) to attach targets to
 * the boss's motion nodes. BossTargetImpl.h defines Impl (nested name inferred). */
class BossTarget : public Task {
  public:
    class Impl;

    BossTarget(Task *parent, BossVarParam *param);
    virtual ~BossTarget();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossTarget, 0x30);

#endif
