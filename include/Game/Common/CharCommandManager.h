#ifndef GAME_COMMON_CHARCOMMANDMANAGER_H
#define GAME_COMMON_CHARCOMMANDMANAGER_H

#include "Game/System/Singleton.h"
#include "Game/System/BitSet.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class CharCommand;
class CharCommandUnit;

namespace boost {
template <class T> class shared_ptr;
}

/* The queues of the commands that are sent to character infos. The North American Xbox release
 * names the class and Cancel in a message of the function at 0x4FA30, and SendCommand in one of the
 * function at 0x4FF40. The names of the other functions are inferred from what they do. The one
 * instance is constructed on first use by CreateStatic<CharCommandManager>::Create, expanded into
 * the accessor Singleton<...>::Instance (USA (GUPE8P) 0x8009978C, in an earlier file; template use
 * inferred from code identical to the other accessors of that kind).
 *
 * A command is queued by its priority, in one of two sets of seven queues. Update passes on the
 * commands of the current set. Those that are sent meanwhile go to the other set, which is the
 * current one in the next frame. */
class CharCommandManager {
  public:
    /* The set of queues and the priority are enumerations in the original too: the members that
     * hold them are words in the GameCube releases (USA (GUPE8P) 0x801D9FD0 and 0x801D9F0C) and
     * single bytes in the PS2 release (SLUS-21261, 0x2C4760 and 0x2C466C), as the enumerations of
     * the two compilers are. The names are inferred. */
    enum QueueSet { QUEUE_SET_0, QUEUE_SET_1, QUEUE_SET_COUNT };

    /* Update passes the commands on in this order. The player's controls send
     * AccelerateInputCommand with 1 and most of their other commands with 2. Most gadgets use 4. */
    enum Priority {
        PRIORITY_0,
        PRIORITY_1,
        PRIORITY_2,
        PRIORITY_3,
        PRIORITY_4,
        PRIORITY_5,
        PRIORITY_6,
        PRIORITY_COUNT
    };

    /* A bit number of m_flags (name inferred): SendCommand accepts commands only while it is set.
     * CharCommandManagerTask's constructor sets it; its destructor and Reset clear it. */
    enum Flag { FLAG_ACCEPTS_COMMANDS = 0 };

    /* Set and clear FLAG_ACCEPTS_COMMANDS. Matching workaround: both are inferred inline members
     * (names inferred). The PS2 release (SLUS-21261) calls Instance() where they are used (see
     * Singleton.h), in CharCommandManagerTask's constructor (0x2C4524) and destructor (0x2C4404).
     * Revisit when a release with a copy turns up. */
    void AcceptCommands() {
        m_flags.Set(FLAG_ACCEPTS_COMMANDS);
    }
    void RefuseCommands() {
        m_flags.Reset(FLAG_ACCEPTS_COMMANDS);
    }
    /* Deletes the commands of the current set, then calls Reset. */
    void Finalize();
    /* Empties the queues of both sets without deleting their commands and clears
     * FLAG_ACCEPTS_COMMANDS. */
    void Reset();
    /* Deletes the commands of a priority with ClearQueue, unless Update is at that priority or
     * already beyond it. */
    void Cancel(Priority priority);
    /* Queues command for unit and returns true. setBits are set in the command's m_flags before,
     * and only keepBits are kept. The manager owns the command from then on. While
     * FLAG_ACCEPTS_COMMANDS is clear, the command is deleted instead and false is returned.
     * Requirements (unchecked): command must not be null when it is queued (its m_unit is assigned,
     * USA (GUPE8P) 0x801D9FA4), and its priority must be from 0 to 6. The North American Xbox
     * release reports a priority below 0 or above 7 (0x4FF7F). */
    bool SendCommand(CharCommand *command, boost::shared_ptr<CharCommandUnit> unit, u8 setBits,
                     u8 keepBits);
    /* Deletes the commands of a priority in the current set and empties their queue. priority is
     * not checked: PRIORITY_COUNT is not valid. */
    void ClearQueue(Priority priority);
    /* Passes on the commands of the current set, deletes them and makes the other set the current
     * one. CharCommandManagerTask calls it once per frame; dt is not used. */
    void Update(float dt);

    /* 0x00 */ bool m_isUpdating; /* true while Update runs */
    /* 0x04 */ QueueSet m_currentSet;
    /* 0x08 */ Priority m_currentPriority; /* PRIORITY_COUNT while Update does not run */
    /* 0x0C */ std::vector<CharCommand *> m_queues[QUEUE_SET_COUNT][PRIORITY_COUNT];
    /* 0xB4 */ BitSet32 m_flags; /* Flag bits */

  private:
    /* Only CreateStatic::Create constructs the manager, as its function-local static. The
     * constructor reserves 0x40 entries in each queue and leaves m_isUpdating, m_currentSet and
     * m_currentPriority unset: it relies on the zeroed static storage, and stageInitialize calls
     * Reset before it creates the task. */
    CharCommandManager();
    friend class Sonicteam::System::CreateStatic<CharCommandManager>;
    ~CharCommandManager();

    /* Copying unrecovered: the queues own the commands they hold. */
    CharCommandManager(const CharCommandManager &);
    CharCommandManager &operator=(const CharCommandManager &);
};
CHECK_SIZEOF_GC(CharCommandManager, 0xB8);

typedef Sonicteam::System::Singleton<CharCommandManager,
                                     Sonicteam::System::CreateStatic<CharCommandManager> >
    CharCommandManagerSingleton;

#endif
