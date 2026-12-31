#ifndef GAME_COMMON_CHARCOMMAND_H
#define GAME_COMMON_CHARCOMMAND_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <string>
#include "layout_check.h"

class CharCommandUnit;
class CharInfo;

/* CharCommand (class name from RTTI): the base of the commands that are sent to character infos.
 * Its operator new only calls AllocateMemory with the size and HEAP_ETC. The deleting destructors
 * call its class operator delete(void *, size_t) (0x801D9C64) with the size of their class. The
 * constructor and the destructor are defined in the class. The original has one copy of each
 * (0x8006E454 and 0x8006E3A4), emitted where an inline function's out-of-line copy goes: after
 * AccelerateCommand's constructor (0x8006E354), the first function in the link that calls the
 * constructor, the destructor's copy first, each followed by the copy of the same function of the
 * weak pointer at 0xC (0x8006E404 and 0x8006E4A8). Neither is expanded at its uses: each calls the
 * weak pointer's inline constructor or destructor. */
class CharCommand {
  public:
    /* The types of the common commands (CharCommonCommand.h), with the names that their
     * GetName returns. The other groups of commands have types of their own:
     * Player::PlayerCommand::Type (from 0x100), EnemyBaseAI::CommandType (from 0x201),
     * GadgetCommand::GadgetCommand::Type (from 0x301), Player::Npc::NpcCommand::Type (from 0x401)
     * and Boss::Diablon::ToUnderCommand::Type (0x501). */
    enum Type {
        TYPE_ACCELERATE_INPUT = 0x1,
        TYPE_SET_POSITION,
        TYPE_SET_ANGLE,
        TYPE_CLR_VELOCITY,
        TYPE_SET_VELOCITY,
        TYPE_ACCELERATE,
        TYPE_DAMAGE,
        TYPE_DEAD,
        TYPE_SWITCH,
        TYPE_WALL_JUMP,
        TYPE_RIDE,
        TYPE_LEAVE,
        TYPE_USE,
        TYPE_READY,
        TYPE_CANCEL,
        TYPE_RECOVER,
        TYPE_PICKUP,
        TYPE_CAST,
        TYPE_THROW,
        TYPE_VACUUM,
        TYPE_CONTROL_VEHICLE,
        TYPE_ANNOUNCE_ATTACK,
        TYPE_SET_TRANSPARENT,
        TYPE_SET_LIGHT,
        TYPE_GENERATE,
        TYPE_BIND,
        TYPE_RELEASE,
        TYPE_SCORE,
        TYPE_SPRING
    };

    CharCommand(u16 type, int priority) : m_type(type), m_priority(priority) {
        m_flags = 0;
        m_comId = 0;
    }
    virtual ~CharCommand() {}
    /* Carries the command out on receiver (0x801D9CFC, empty here); most overrides then set
     * FLAG_RECEIVED. The handlers of players, NPCs and enemies call it for a command that is not
     * marked yet. The name follows the text "Command isn't execute !", which handlers of the E3
     * 2005 prototype (G9SJ8P) print when this call does not mark the command either (0x8008D9A4,
     * 0x800CCC90 and 0x80251234 there), and the original name CharInfo::ExecuteCommand. The North
     * American Xbox release passes receiver by reference: its overrides take one word on the stack
     * (Player::PickupWeaponCommand's at 0x88440, for example), and a weak pointer has two. */
    virtual void Execute(const boost::weak_ptr<CharInfo> &receiver);
    /* GetName (0x801D9CA8) returns the command's name, "Unknown" here. GetDescription (0x801D9CB0)
     * returns that name too; some overrides add the values that the command keeps. The names of
     * both are inferred. Both are const: the overrides that print values load them as in the
     * original only when this is a pointer to const (measured with this compiler;
     * ControlVehicleCommand's loads m_control before the register saves, 0x801DAD54). */
    virtual std::string GetDescription() const;
    virtual const char *GetName() const;

    /* Sets FLAG_RECEIVED (name inferred from the text named there).
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * Player::Behavior::IgnoreCommandDuringChaosPower, which only sets this bit for some of the
     * types, stays a call in the same file's ChaosControl::OnCommand (USA (GUPE8P) 0x8007BF2C). The
     * compiler does that only to a function that contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    void SetReceived() {
        m_flags |= FLAG_RECEIVED;
    }

    static void *operator new(size_t size);
    static void operator delete(void *command, size_t size);

    /* The bits of m_flags (names inferred). */
    enum Flag {
        /* The manager's Update deletes a command with this bit without handing it on. The North
         * American Xbox release prints a warning there (0x50107): was the command sent through a
         * handle? The free SendCommand clears the bit, and nothing sets it. */
        FLAG_THROUGH_HANDLE = 0x1,
        /* The command was received. Its receivers set it. EggLastMech's handler prints "Command
         * isn't Received !" while it is clear (USA (GUPE8P) 0x802FCD20). */
        FLAG_RECEIVED = 0x2,
        /* The command is for its unit (m_unit). The free SendCommand sets it. */
        FLAG_TO_UNIT = 0x4
    };

    /* 0x04 */ u16 m_type; /* Type, or the enumeration of another group */
    /* Names the set objects that a command without FLAG_TO_UNIT is for (name inferred: the manager
     * passes it to SetManager::GetAdapters). Always 0, and the manager does nothing with them. */
    /* 0x06 */ u8 m_comId;
    /* 0x07 */ u8 m_flags; /* Flag bits */
    /* The place of the command in the manager's order (CharCommandManager::Priority). The check in
     * the North American Xbox release's SendCommand (0x4FF40) calls the value the priority. */
    /* 0x08 */ int m_priority;
    /* The unit that the command is sent to (name inferred); the manager's SendCommand assigns it.
     * If the unit still exists when the manager comes to the command, the unit's handler gets it.
     * The handler does nothing when no function is set (0x8019FF04-0x8019FF14; a new unit's handler
     * is empty). */
    /* 0x0C */ boost::weak_ptr<CharCommandUnit> m_unit;
};
CHECK_SIZEOF(CharCommand, 0x14);

#endif
