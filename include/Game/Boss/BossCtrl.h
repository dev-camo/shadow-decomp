#ifndef GAME_BOSS_BOSSCTRL_H
#define GAME_BOSS_BOSSCTRL_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;

/* BossCtrl (RTTI name). The constructor (0x80179B3C) passes the parent, this task and the boss
 * variables to Impl, which creates the other boss tasks and manages the control units. Update
 * passes the character frame time to Impl. BossCtrl.cpp defines Impl (nested name inferred). */
class BossCtrl : public Task {
  public:
    class Impl;

    BossCtrl(Task *parent, BossVarParam *varParam);
    virtual ~BossCtrl();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(BossCtrl, 0x30);

#endif
