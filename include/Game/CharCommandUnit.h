#ifndef GAME_CHARCOMMANDUNIT_H
#define GAME_CHARCOMMANDUNIT_H

#include "Game/Callback.h"
#include "Game/CharCommand.h"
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

    /* The command manager's dispatch loop (fn_801DA204) calls it with each queued command that has
     * bit 2 of its m_flags set and bit 0 clear. Gadgets and other object tasks,
     * EnemyCharInfo::fn_8019FD64 and the ShadowExecuter constructor store their command handlers in
     * it (name inferred). */
    /* 0x04 */ CallbackSlot<void, CharCommand &> m_handler;
};
CHECK_SIZEOF(CharCommandUnit, 0x10);

/* Passes command to the command manager's SendCommand with a copy of unit, 4 and 0xFE, on the
 * manager's Singleton instance (0x801D9C0C; named after that member, name inferred; unit is taken
 * by value, as its callers pass a copy). */
void SendCommand(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command);

#endif
