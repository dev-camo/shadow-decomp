#ifndef GAME_BOSS_BOSSMOTION_H
#define GAME_BOSS_BOSSMOTION_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;

/* BossMotion (RTTI name). BossCtrl::Impl creates this task (0x8017A154) to set up the
 * boss's motion and update it each frame. BossMotion.cpp defines Impl (nested name inferred). */
class BossMotion : public Task {
  public:
    class Impl;

    BossMotion(Task *parent, BossVarParam *param);
    virtual ~BossMotion();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossMotion, 0x30);

#endif
