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
 * its Update passes g_gameState.frameTime.characterFrameTime to the object's update (all defined in
 * BossAfterCtrl.cpp). */
class BossAfterCtrl : public Task {
  public:
    BossAfterCtrl(Task *parent, BossVarParam *param);
    virtual ~BossAfterCtrl();
    /* Requires the object at 0x28 and the variables it borrows to be live, and the variables'
     * control unit list to be installed: BossCtrl's object installs it (USA 0x8017A13C) before it
     * constructs this task (0x8017A1A8) and clears the pointer in its destructor (0x80179FE0); the
     * object's update loads it without a null test (0x801F1D3C, and again in its loop). */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkBossAfterCtrlImpl_801F1E1C> m_impl;
};
CHECK_SIZEOF(BossAfterCtrl, 0x30);

#endif
