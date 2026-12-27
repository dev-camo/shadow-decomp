#ifndef GAME_BOSSCTRL_H
#define GAME_BOSSCTRL_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct BossVarParam;
/* The task's object, defined in the task's file (placeholder name after its constructor). */
class UnkBossCtrlImpl_8017A108;

/* BossCtrl (class name from RTTI, with Task as its only base): a child task that a boss creates for
 * its variables. The constructor (0x80179B3C) creates the object at 0x28 and passes it the parent,
 * itself and the variables; the object creates the boss's other tasks and keeps the control unit
 * list. Update runs the control units through that object. */
class BossCtrl : public Task {
  public:
    BossCtrl(Task *parent, BossVarParam *varParam);
    virtual ~BossCtrl();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossCtrlImpl_8017A108> m_impl;
};
CHECK_SIZEOF(BossCtrl, 0x30);

#endif
