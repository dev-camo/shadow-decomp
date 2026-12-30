#ifndef GAME_BOSSTARGETIMPL_H
#define GAME_BOSSTARGETIMPL_H

#include "Game/BossTarget.h"
#include "Game/Target.h"
#include "Game/SharedList.h"
#include "layout_check.h"

/* Boss control units walk this list through BossVarParam::m_bossTarget. */
class BossTarget::Impl {
  public:
    Impl(BossVarParam *param);
    ~Impl();
    void Update(float dt);

    /* 0x00 */ SharedList<Target> m_targets;
    /* 0x10 */ BossVarParam *m_param;
};
CHECK_SIZEOF(BossTarget::Impl, 0x14);

#endif
