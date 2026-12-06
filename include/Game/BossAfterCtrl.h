#ifndef GAME_BOSSAFTERCTRL_H
#define GAME_BOSSAFTERCTRL_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

class BossVarParam;
/* The task's object (placeholder name after its constructor). */
class UnkBossAfterCtrlImpl_801F1E1C;

/* BossAfterCtrl (class name from RTTI, with Task as its only base; task name "AfterCtrl"): a task
 * that BossCtrl's object creates for a boss (constructor call at 0x8017A1A8). Its constructor
 * (0x801F1CB0) stores a new object, constructed with the variables, in the scoped_ptr at 0x28, and
 * its Update passes the float at 0x20 of lbl_8057D6A0 to the object's update (all defined in
 * BossAfterCtrl.cpp). */
class BossAfterCtrl : public Task {
  public:
    BossAfterCtrl(Task *parent, BossVarParam *param);
    virtual ~BossAfterCtrl();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossAfterCtrlImpl_801F1E1C> m_impl;
};
CHECK_SIZEOF(BossAfterCtrl, 0x30);

#endif
