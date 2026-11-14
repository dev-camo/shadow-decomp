#ifndef GAME_BOSSAFTERCTRL_H
#define GAME_BOSSAFTERCTRL_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

class BossVarParam;
/* The task's object (placeholder name after its constructor). */
class UnkBossAfterCtrlImpl_801F1E1C;

/* BossAfterCtrl (class name from RTTI, with Task as its only base; task name "AfterCtrl"): a task
 * that BossCtrl's object creates for a boss (0x8017A1A8). Its constructor (0x801F1CB0) creates the
 * object at 0x28 with the variables, and its Update passes the float at 0x20 of lbl_8057D6A0 to the
 * object's update. Only the constructor, destructor, Update and the member at 0x28 are
 * declared. */
class BossAfterCtrl : public Task {
  public:
    BossAfterCtrl(Task *parent, BossVarParam *param);
    virtual ~BossAfterCtrl();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossAfterCtrlImpl_801F1E1C> m_impl;
};
CHECK_SIZEOF(BossAfterCtrl, 0x30);

#endif
