#ifndef GAME_CHARCOMMAND_H
#define GAME_CHARCOMMAND_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <string>
#include "layout_check.h"

class CharCommandUnit;
class CharInfo;

/* CharCommand (class name from RTTI): the base of the commands that are sent to character infos.
 * Its operator new only calls fn_80049B90 with the size and 2 (purpose unknown). The deleting
 * destructors call its class operator delete(void *, size_t) (0x801D9C64) with the size of their
 * class.
 * The constructor and the destructor are defined in the class. The original has one copy of each
 * (0x8006E454 and 0x8006E3A4), emitted where an inline function's out-of-line copy goes: after
 * AccelerateCommand's constructor (0x8006E354), the first function in the link that calls the
 * constructor, the destructor's copy first, each followed by the copy of the same function of the
 * weak pointer at 0xC (0x8006E404 and 0x8006E4A8). Neither is expanded at its uses: each calls
 * the weak pointer's inline constructor or destructor. */
class CharCommand {
  public:
    CharCommand(u16 id, int priority) : m_type(id), m_priority(priority) {
        m_flags = 0;
        field_0x6 = 0;
    }
    virtual ~CharCommand() {}
    /* The three slots after the destructor, named after CharCommand's implementations (their names
     * and meanings are not known; the derived command classes declare the overrides that their
     * original vtables hold). The first is empty here (0x801D9CFC); the EggLastMech boss's command
     * handler calls it with a weak pointer to the boss for a command that is not marked with
     * FLAG_RECEIVED. The second (0x801D9CB0) returns a std::string built from the third's result.
     * The third (0x801D9CA8) returns a string from .sdata2; the boss's handler prints it with the
     * command id when that call did not mark it either. The parameter and return types are inferred
     * from those uses. The second and the third are const member functions: the print overrides
     * schedule their member loads as in the original only when this is a pointer to const (measured
     * with this compiler); ControlVehicleCommand's, for example, loads m_control before the
     * register saves (0x801DAD54 in the override at 0x801DAD4C). The third is called through the
     * second's this. */
    virtual void fn_801D9CFC(boost::weak_ptr<CharInfo> receiver);
    virtual std::string fn_801D9CB0() const;
    virtual const char *fn_801D9CA8() const;

    /* Sets FLAG_RECEIVED (name inferred from the text named there).
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * fn_8007C810, which only sets this bit for some of the types, stays a call in the same file's
     * Player::Behavior::ChaosControl::fn_80072420 (USA (GUPE8P) 0x8007BF2C), which the compiler
     * does only to a function that contains a call that could be expanded as well. Revisit when a
     * release with a copy turns up. */
    void SetReceived() {
        m_flags |= FLAG_RECEIVED;
    }

    static void *operator new(size_t size);
    static void operator delete(void *command, size_t size);

    /* A bit of m_flags: the command was received. Its receivers set it. EggLastMech's handler
     * prints "Command isn't Received !" while it is clear (USA (GUPE8P) 0x802FCD20); the receivers
     * of the E3 2005 prototype (G9SJ8P) print "Command isn't execute !" (0x8008D9A4, 0x800CCC90 and
     * 0x80251234 there). */
    enum { FLAG_RECEIVED = 0x2 };

    /* 0x04 */ u16 m_type; /* the id (handlers switch on it) */
    /* 0x06 */ u8 field_0x6;
    /* 0x07 */ u8 m_flags; /* FLAG_RECEIVED and the bits of the manager's SendCommand */
    /* The command manager keeps a queue for each priority from 0 to 6 and passes them on in this
     * order. The check in the North American Xbox release's SendCommand (0x4FF40) calls the value
     * the priority. */
    /* 0x08 */ int m_priority;
    /* The command unit that receives the command (name inferred). SendCommand assigns it from the
     * shared pointer that it is given with the command (Player::PlayerBase's ReceiveCommand passes
     * the unit at its 0x21C through SendCommand). For a command with bit 2 of m_flags set and
     * bit 0 clear, fn_801DA204 locks it and, if the unit still exists, passes the command to the
     * unit's handler wrapper, which calls the callback only when one is set (0x8019FF04-0x8019FF14;
     * a new unit's handler is empty). */
    /* 0x0C */ boost::weak_ptr<CharCommandUnit> m_unit;
};
CHECK_SIZEOF(CharCommand, 0x14);

namespace Player {

class PlayerBase;

/* Player::PlayerCommand (class name from RTTI): a command with an id, which sets its vtable. The
 * constructor and the destructor are defined in the class, as CharCommand's are: the original's
 * only copies (0x8006EE30 and 0x8006EDD4, the destructor's first) follow the command constructor
 * at 0x8006ED90, the first function in the link that calls the constructor. id is an int here: the
 * constructor narrows it for CharCommand's (a clrlwi). */
class PlayerCommand : public CharCommand {
  public:
    PlayerCommand(int id, int priority) : CharCommand(id, priority) {}
    virtual ~PlayerCommand() {}
    virtual const char *fn_801D9CA8() const; /* 0x8009CCE4 */

  protected:
    /* Locks receiver and dynamic-casts it to Player::PlayerBase (USA (GUPE8P) 0x8009CC30). */
    boost::shared_ptr<PlayerBase> fn_8009CC30(const boost::weak_ptr<CharInfo> &receiver);
};
CHECK_SIZEOF(PlayerCommand, 0x14);

} // namespace Player

#endif
