#ifndef GAME_CHARCOMMANDMANAGER_H
#define GAME_CHARCOMMANDMANAGER_H

#include "Game/Singleton.h"
#include "Game/UnkBitFlags_80014E04.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

class CharCommand;
class CharCommandUnit;

namespace boost {
template <class T> class shared_ptr;
}

/* The queues of the commands sent to character infos. The North American Xbox release names the
 * class and Cancel in a message of the function at 0x4FA30, and SendCommand in one of the function
 * at 0x4FF40. Its one instance is constructed on first use by
 * CreateStatic<CharCommandManager>::Create, expanded into the accessor Singleton<...>::Instance
 * (USA (GUPE8P) 0x8009978C, in an earlier file; template use inferred from code identical to the
 * other accessors of that kind). A command is queued by its priority in one of two sets of seven
 * queues: field_0x4 selects the set that is passed on, and commands queued while that set is being
 * passed on go to the other set. */
class CharCommandManager {
  public:
    /* Deletes the commands in every queue of the current set (fn_801DA0DC for priorities 0 to 6),
     * then calls fn_801D9E4C. */
    void fn_801D9E00();
    /* Empties all fourteen queues without deleting their commands, sets field_0x8 to 7, clears
     * field_0x0 and field_0x4, and clears bit 0 of field_0xB4. */
    void fn_801D9E4C();
    /* Calls fn_801DA0DC(priority) when field_0x8 is 7 or when priority is greater than field_0x8.
     * priority is not checked: valid values are 0 to 6. */
    void Cancel(int priority);
    /* Queues command (signature inferred from the only caller, SendCommand). The caller gives up
     * command in both cases. While bit 0 of field_0xB4 is clear, command is deleted (a null command
     * is left alone) and false is returned. Otherwise command must point to a live CharCommand,
     * since its m_unit is addressed and assigned without a null check (USA (GUPE8P) 0x801D9FA4); it
     * is queued and true is returned, and the manager owns it from then on (fn_801DA204 and
     * fn_801DA0DC delete queued commands, fn_801D9E4C drops them without deleting). */
    bool SendCommand(CharCommand *command, boost::shared_ptr<CharCommandUnit> unit, u8 setBits,
                     u8 keepBits);
    /* Deletes the commands of a priority in the current set and empties their queue. priority is
     * not checked: valid values are 0 to 6. */
    void fn_801DA0DC(int priority);
    /* Passes on the queued commands of the current set (the task's Update; dt is not used). */
    void fn_801DA204(float dt);

    /* 0x00 */ u8 field_0x0;  /* 1 while fn_801DA204 runs */
    /* 0x04 */ int field_0x4; /* the current set, 0 or 1 */
    /* 0x08 */ int field_0x8; /* the priority fn_801DA204 is at; 7 when it is not running */
    /* 0x0C */ std::vector<CharCommand *> field_0xC[2][7];
    /* Bit 0 is set by CharCommandManagerTask's constructor and cleared by its destructor and by
     * fn_801D9E4C; SendCommand accepts commands only while it is set. */
    /* 0xB4 */ UnkBitFlags_80014E04 field_0xB4;

  private:
    /* Only CreateStatic::Create constructs the manager, as its function-local static. The
     * constructor reserves 0x40 entries in each queue and leaves field_0x0, field_0x4 and field_0x8
     * unset: it relies on the zeroed static storage, and stageInitialize calls fn_801D9E4C before
     * it creates the task. */
    CharCommandManager();
    friend class Sonicteam::System::CreateStatic<CharCommandManager>;
    ~CharCommandManager();

    /* Copying unrecovered: the queues own the commands they hold. */
    CharCommandManager(const CharCommandManager &);
    CharCommandManager &operator=(const CharCommandManager &);
};
CHECK_SIZEOF(CharCommandManager, 0xB8);

typedef Sonicteam::System::Singleton<CharCommandManager,
                                     Sonicteam::System::CreateStatic<CharCommandManager> >
    CharCommandManagerSingleton;

#endif
