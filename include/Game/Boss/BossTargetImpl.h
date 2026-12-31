#ifndef GAME_BOSS_BOSSTARGETIMPL_H
#define GAME_BOSS_BOSSTARGETIMPL_H

#include "Game/Boss/BossTarget.h"
#include "Game/Common/Target.h"
#include "Game/System/SharedList.h"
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
