#ifndef GAME_BOSS_BOSSRENDER_H
#define GAME_BOSS_BOSSRENDER_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;

/* BossRender (RTTI name). BossCtrl::Impl creates this task (0x8017A1C4) and stores it in
 * BossVarParam::m_render (0x8017A1D4). The task clones the boss's clump into the world, sets its
 * frame from the character info while the boss has no motion and fades it in and out.
 * BossRender.cpp defines Impl (nested name inferred). */
class BossRender : public Task {
  public:
    class Impl;

    BossRender(Task *parent, BossVarParam *param);
    virtual ~BossRender();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossRender, 0x30);

#endif
