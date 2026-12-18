#ifndef GAME_BOSSCHARINFO_H
#define GAME_BOSSCHARINFO_H

#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* BossCharInfo (class name from RTTI, with CharInfo as its only base): the 0x6C-byte character
 * info of a boss. The constructor (0x80233158) passes arg0 to CharInfo. */
class BossCharInfo : public CharInfo {
  public:
    BossCharInfo(int arg0);
    virtual ~BossCharInfo();

    /* The constructor assigns it a new CharCommandUnit. */
    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
};
CHECK_SIZEOF(BossCharInfo, 0x6C);

#endif
