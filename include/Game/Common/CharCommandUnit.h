#ifndef GAME_COMMON_CHARCOMMANDUNIT_H
#define GAME_COMMON_CHARCOMMANDUNIT_H

#include "Game/System/Callback.h"
#include "Game/Common/CharCommand.h"
#include "boost/function.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The handler of the commands sent to a character info (name inferred). */
typedef boost::function1<void, CharCommand &> CharCommandHandler;
CHECK_SIZEOF(CharCommandHandler, 0xC);

/* CharCommandUnit (class name from the RTTI of the vtable at 0x8053D118): the 0x10-byte object
 * that a GadgetCharInfo or an EnemyCharInfo holds in a shared pointer at 0x64. Its constructor at
 * 0x801DA780 sets the vtable and initialises the handler at 0x4. The whole object is mapped. The
 * vtable holds only the destructor; the zero word after it pads the end of the file's data. */
class CharCommandUnit {
  public:
    CharCommandUnit();
    virtual ~CharCommandUnit();

    /* CharCommandManager::Update calls the handler if the unit is still alive. EnemyCharInfo
     * also calls it directly for Bind. Gadgets and other tasks, EnemyCharInfo::SetCommandHandler
     * and the ShadowExecuter constructor store their handlers here (name inferred). */
    /* 0x04 */ CallbackSlot<void, CharCommand &> m_handler;
};
CHECK_SIZEOF(CharCommandUnit, 0x10);

/* Sends command to unit through the command manager (0x801D9C0C, in CharCommand.cpp; named
 * after the manager's function, name inferred; unit is taken by value, as its callers pass a
 * copy). */
void SendCommand(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command);

#endif
