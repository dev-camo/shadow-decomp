#ifndef GAME_BOSS_BOSSCHARINFO_H
#define GAME_BOSS_BOSSCHARINFO_H

#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* BossCharInfo (class name from RTTI, with CharInfo as its only base): the 0x6C-byte character
 * info of a boss. Its members are inline: the copies the linker keeps (USA (GUPE8P) 0x80233158
 * for the constructor) are in BlackBull0210.cpp, the first boss file that builds one. */
class BossCharInfo : public CharInfo {
  public:
    /* Sets the category to CATEGORY_ENEMY and creates the command unit. */
    BossCharInfo(Id id) : CharInfo(id) {
        m_category = CATEGORY_ENEMY;
        m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    }
    virtual ~BossCharInfo() {}
    /* Passes command to m_commandUnit (SendCommand) when there is one, else deletes it
     * (behaviour inferred from the body). */
    virtual void ReceiveCommand(CharCommand *command) {
        if (m_commandUnit) {
            SendCommand(m_commandUnit, command);
        } else {
            delete command;
        }
    }

    /* 0x64 */ boost::shared_ptr<CharCommandUnit> m_commandUnit;
};
CHECK_SIZEOF_GC(BossCharInfo, 0x6C);
CHECK_SIZEOF_PS2(BossCharInfo, 0x90);

#endif
