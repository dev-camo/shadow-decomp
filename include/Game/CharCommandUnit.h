#ifndef GAME_CHARCOMMANDUNIT_H
#define GAME_CHARCOMMANDUNIT_H

#include "Game/CharCommand.h"
#include "boost/function.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The handler of the commands sent to a character info (name inferred). */
typedef boost::function1<void, CharCommand &> CharCommandHandler;
CHECK_SIZEOF(CharCommandHandler, 0xC);

/* The class of CharCommandUnit's handler member (placeholder name: the binary does not name it).
 * Its constructor (0x801DA7C0) only runs function1's default constructor (0x801DA7F0), and its
 * destructor (0x801DA734) only destroys the function1 at offset 0, passing -1 as for a member
 * rather than 0 as for a base class: the function1 is its one member.
 *
 * Matching workaround: the class is inferred from those two out-of-line functions. Its name, any
 * member functions and whether its constructor and destructor are written or implicit are
 * unknown. Revisit when the original class is identified. */
class UnkCharCommandCallback_801DA7C0 {
  public:
    /* Clears the stored handler (name inferred; out-of-line copy at USA 0x80078C2C). */
    void Clear() {
        field_0x0.clear();
    }
    /* Replaces the stored handler (out-of-line copy at USA (GUPE8P) 0x800729B0, calling
     * function1::operator= at 0x800729E0; called e.g. by FlyTypeExecuter's constructor at
     * 0x801EC9EC). */
    UnkCharCommandCallback_801DA7C0 &operator=(const CharCommandHandler &f) {
        field_0x0 = f;
        return *this;
    }

    /* 0x0 */ CharCommandHandler field_0x0;
};
CHECK_SIZEOF(UnkCharCommandCallback_801DA7C0, 0xC);

/* CharCommandUnit (class name from the RTTI of the vtable at 0x8053D118): the 0x10-byte object
 * that a GadgetCharInfo or an EnemyCharInfo holds in a shared pointer at 0x64. Its constructor at
 * 0x801DA780 sets the vtable and initialises the handler at 0x4. The whole object is mapped. The
 * vtable holds only the destructor; the zero word after it pads the end of the file's data. */
class CharCommandUnit {
  public:
    CharCommandUnit();
    virtual ~CharCommandUnit();

    /* The command manager's dispatch loop (fn_801DA204) calls its function1 through fn_8019FEF8
     * with each queued command that has bit 2 of its m_flags set and bit 0 clear. Gadgets and
     * other object tasks, EnemyCharInfo::fn_8019FD64 and the ShadowExecuter constructor store
     * their command handlers in it (name inferred). */
    /* 0x04 */ UnkCharCommandCallback_801DA7C0 m_handler;
};
CHECK_SIZEOF(CharCommandUnit, 0x10);

/* Passes command to the command manager's SendCommand with a copy of unit, 4 and 0xFE, on the
 * manager's Singleton instance (0x801D9C0C; behaviour from its body, name a placeholder; unit is
 * taken by value, as its callers pass a copy). */
extern "C" void fn_801D9C0C(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command);

/* Calls handler with command when the handler is set (0x8019FEF8; behaviour from its body, name a
 * placeholder, parameter types inferred). Its callers are EnemyCharInfo::fn_8019FED0 and the
 * command manager's dispatch loop (fn_801DA204, at 0x801DA2B4), each with the handler of a command
 * unit. */
void fn_8019FEF8(const CharCommandHandler &handler, CharCommand *command);

#endif
