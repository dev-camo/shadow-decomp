#ifndef GAME_GAMEINFO_TGISCOREDISPLAY_H
#define GAME_GAMEINFO_TGISCOREDISPLAY_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the task's file (class name from the RTTI name of its
 * draw callback's binder). */
class TGiScoreDisplayImpl;

/* TGiScoreDisplay (class name from RTTI): the task of the in-game display that shows the stage
 * time, a second time while one is running, and in one-player play three counters of player 0's
 * entry, or in two-player play the stars of the CSD project 2P_Star. It owns an implementation object that draws through its own draw
 * layer; its Update shrinks the timer digits' pulse. TGameInfomation's constructor creates it.
 * Member names are inferred. */
class TGiScoreDisplay : public Task {
  public:
    explicit TGiScoreDisplay(Task *parent);
    virtual ~TGiScoreDisplay();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<TGiScoreDisplayImpl> m_impl;
};
CHECK_SIZEOF(TGiScoreDisplay, 0x30);

#endif
