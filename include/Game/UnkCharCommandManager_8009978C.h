#ifndef GAME_UNKCHARCOMMANDMANAGER_8009978C_H
#define GAME_UNKCHARCOMMANDMANAGER_8009978C_H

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

/* The queues of the commands sent to character infos (placeholder name: the binary does not name
 * the class). Its one instance is constructed on first use by
 * Sonicteam::System::CreateStatic<UnkCharCommandManager_8009978C>::Create, expanded into the
 * accessor Singleton<...>::Instance (USA (GUPE8P) 0x8009978C, in an earlier file; template use
 * inferred from code identical to the other accessors of that kind). A command is queued by the
 * index in its field_0x8 in one of two sets of seven queues: field_0x4 selects the set that is
 * passed on, and commands queued while that set is being passed on go to the other set. */
class UnkCharCommandManager_8009978C {
  public:
    /* Deletes the commands in every queue of the current set (fn_801DA0DC for indices 0 to 6),
     * then calls fn_801D9E4C. */
    void fn_801D9E00();
    /* Empties all fourteen queues without deleting their commands, sets field_0x8 to 7, clears
     * field_0x0 and field_0x4, and clears bit 0 of field_0xB4. */
    void fn_801D9E4C();
    /* Calls fn_801DA0DC(index) when field_0x8 is 7 or when index is greater than field_0x8.
     * index is not checked: valid indices are 0 to 6. */
    void fn_801D9F00(int index);
    /* Queues command (signature inferred from the only caller, fn_801D9C0C). The caller gives up
     * command in both cases. While bit 0 of field_0xB4 is clear, command is deleted (a null command
     * is left alone) and false is returned. Otherwise command must point to a live CharCommand,
     * since its m_unit is addressed and assigned without a null check (USA (GUPE8P) 0x801D9FA4); it
     * is queued and true is returned, and the manager owns it from then on (fn_801DA204 and
     * fn_801DA0DC delete queued commands, fn_801D9E4C drops them without deleting). */
    bool fn_801D9F3C(CharCommand *command, boost::shared_ptr<CharCommandUnit> unit, u8 setBits,
                     u8 keepBits);
    /* Deletes the commands in queue index of the current set and empties that queue. index is not
     * checked: valid indices are 0 to 6. */
    void fn_801DA0DC(int index);
    /* Passes on the queued commands of the current set (the task's Update; dt is not used). */
    void fn_801DA204(float dt);

    /* 0x00 */ u8 field_0x0;  /* 1 while fn_801DA204 runs */
    /* 0x04 */ int field_0x4; /* the current set, 0 or 1 */
    /* 0x08 */ int field_0x8; /* the index fn_801DA204 is at; 7 when it is not running */
    /* 0x0C */ std::vector<CharCommand *> field_0xC[2][7];
    /* Bit 0 is set by CharCommandManagerTask's constructor and cleared by its destructor and by
     * fn_801D9E4C; fn_801D9F3C accepts commands only while it is set. */
    /* 0xB4 */ UnkBitFlags_80014E04 field_0xB4;

  private:
    /* Only CreateStatic::Create constructs the manager, as its function-local static. The
     * constructor reserves 0x40 entries in each queue and leaves field_0x0, field_0x4 and field_0x8
     * unset: it relies on the zeroed static storage, and stageInitialize calls fn_801D9E4C before
     * it creates the task. */
    UnkCharCommandManager_8009978C();
    friend class Sonicteam::System::CreateStatic<UnkCharCommandManager_8009978C>;
    ~UnkCharCommandManager_8009978C();

    /* Copying unrecovered: the queues own the commands they hold. */
    UnkCharCommandManager_8009978C(const UnkCharCommandManager_8009978C &);
    UnkCharCommandManager_8009978C &operator=(const UnkCharCommandManager_8009978C &);
};
CHECK_SIZEOF(UnkCharCommandManager_8009978C, 0xB8);

typedef Sonicteam::System::Singleton<
    UnkCharCommandManager_8009978C,
    Sonicteam::System::CreateStatic<UnkCharCommandManager_8009978C> >
    UnkCharCommandManagerSingleton;

#endif
