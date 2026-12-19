#ifndef GAME_TSTAGEKEYNOINPUT_H
#define GAME_TSTAGEKEYNOINPUT_H

#include "Game/Task.h"
#include "layout_check.h"

/* TStageKeyNoInput (class name from RTTI): idle-timeout task that resets its timer on input
 * and requests stage action 0x10 when the timeout elapses. Member names are inferred. */
class TStageKeyNoInput : public Task {
  public:
    TStageKeyNoInput(Task *parent, float timeout);
    virtual ~TStageKeyNoInput();
    virtual void Update(float dt);

    /* 0x28 */ float m_elapsed;
    /* 0x2C */ float m_timeout;
    /* 0x30 */ s32 m_delayFrames;
};
CHECK_SIZEOF(TStageKeyNoInput, 0x38);

#endif
