#ifndef GAME_GAMEINFO_TGIRINGCHALLENGE_H
#define GAME_GAMEINFO_TGIRINGCHALLENGE_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The implementation object, defined in the task's file (class name from the RTTI name of its
 * draw callback's binder). */
class TGiRingChallengeImpl;

/* TGiRingChallenge (class name from RTTI): the task of the in-game display that shows the ring
 * count and, in one-player play, the lives and key counts, from the CSD project InfoWindow (or
 * 2P_Ring in two-player play). It owns an implementation object that draws through its own draw
 * layer; its Update does nothing. TGameInfomation's constructor creates it. Member names are
 * inferred. */
class TGiRingChallenge : public Task {
  public:
    explicit TGiRingChallenge(Task *parent);
    virtual ~TGiRingChallenge();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<TGiRingChallengeImpl> m_impl;
};
CHECK_SIZEOF(TGiRingChallenge, 0x30);

#endif
