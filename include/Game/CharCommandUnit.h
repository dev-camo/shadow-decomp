#ifndef GAME_CHARCOMMANDUNIT_H
#define GAME_CHARCOMMANDUNIT_H

#include "Game/CharCommand.h"
#include "boost/function.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The handler of the commands sent to a character info (name inferred). */
typedef boost::function1<void, CharCommand &> CharCommandHandler;
CHECK_SIZEOF(CharCommandHandler, 0xC);

/* CharCommandUnit (class name from the RTTI of the vtable at 0x8053D118): the 0x10-byte object
 * that a GadgetCharInfo or an EnemyCharInfo holds in a shared pointer at 0x64. Its constructor at
 * 0x801DA780 sets the vtable and initialises the handler at 0x4. The whole object is mapped; the
 * last word of the vtable (after the destructor) is not explained. */
class CharCommandUnit {
  public:
    CharCommandUnit();
    virtual ~CharCommandUnit();

    /* The command manager's dispatch loop (fn_801DA204) calls it with each queued command; the
     * Coaster, FootingBreak and BombServer gadgets bind their command handlers to it (name
     * inferred). */
    /* 0x04 */ CharCommandHandler m_handler;
};
CHECK_SIZEOF(CharCommandUnit, 0x10);

/* Passes command to the command manager's fn_801D9F3C with a copy of unit, 4 and 0xFE, on the
 * object that fn_8009978C returns (0x801D9C0C; behaviour from its body, name a placeholder; unit
 * is taken by value, as its callers pass a copy). */
extern "C" void fn_801D9C0C(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command);

/* Calls handler with command when the handler is set (0x8019FEF8; behaviour from its body, name a
 * placeholder, parameter types inferred). Its callers are EnemyCharInfo::fn_8019FED0 and the
 * command manager's dispatch loop (fn_801DA204, at 0x801DA2B4), each with the handler of a command
 * unit. */
void fn_8019FEF8(const CharCommandHandler &handler, CharCommand *command);

#endif
