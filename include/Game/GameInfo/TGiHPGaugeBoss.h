#ifndef GAME_GAMEINFO_TGIHPGAUGEBOSS_H
#define GAME_GAMEINFO_TGIHPGAUGEBOSS_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the task's file (class name from the RTTI name of its
 * draw callback's binder). */
class TGiHPGaugeBossImpl;

/* TGiHPGaugeBoss (class name from RTTI): the task of the in-game display that shows a boss's gauge,
 * the CSD project BossGauge. It owns an implementation object and updates it every frame.
 * TGameInfomation's constructor creates it. Member names are inferred, and so is that SetValue and
 * SetEnabled are members: they take no object. */
class TGiHPGaugeBoss : public Task {
  public:
    TGiHPGaugeBoss(Task *parent);
    virtual ~TGiHPGaugeBoss();
    virtual void Update(float dt);

    /* Sets the part of the boss's health that the gauge shows, from 0 to 1, and returns the
     * previous one: the scene's frame is the motion's end frame less 1, times 1 less this value.
     * The implementation's constructor sets 1. */
    static float SetValue(float value);
    /* Sets whether the gauge is updated and drawn and returns the previous setting. The
     * implementation's constructor sets false; the bosses switch the gauge on and off. */
    static bool SetEnabled(bool enabled);

    /* 0x28 */ boost::scoped_ptr<TGiHPGaugeBossImpl> m_impl;
};
CHECK_SIZEOF(TGiHPGaugeBoss, 0x30);

#endif
