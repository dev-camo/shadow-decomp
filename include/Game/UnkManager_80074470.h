#ifndef GAME_UNKMANAGER_80074470_H
#define GAME_UNKMANAGER_80074470_H

#include "Game/StageAction.h"
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkManager_80074470;

extern "C" {
/* Returns the manager (behaviour inferred): constructs a function-local static manager on first
 * use, registers its destructor and caches its address in a static pointer, as fn_80074194 does. */
UnkManager_80074470 *fn_80074470(void);
}

/* The manager that fn_80074470 returns (placeholder name): the 0x28-byte static object of that
 * function. It holds the current stage action and the number of the action that is running (0x8)
 * and of the one requested (0xC). Its constructor and member functions are in
 * Game/StageAction.cpp; the implicit destructor, which destroys m_action, is emitted in
 * fn_80074470's file (USA (GUPE8P) 0x800744DC). Member names other than m_action are placeholders. */
class UnkManager_80074470 {
  public:
    /* Requests action 1 unless its byte in field_0x17 or field_0x14 is set, then calls
     * fn_80174590. */
    void fn_80174504();
    /* Calls fn_80174590, then the current action's first virtual function, when there is an
     * action. */
    void fn_80174544();
    /* When the requested action is neither 0 nor the running one, replaces the current action by a
     * new one of the requested number for numbers 1 to 16 (1 clears it; see the definition), makes
     * the request the running action and clears the request unless field_0x17[0] is set. Other
     * numbers, negative ones included, keep the current action but still become the running one. */
    void fn_80174590();
    /* Requests action id unless its byte in field_0x17 is set, or field_0x14 is set and flag is
     * false (parameter types inferred). id must be 0 to 16: it indexes field_0x17 without a range
     * check. */
    void fn_80175EEC(int id, bool flag);
    /* Clears field_0x17 and field_0x14 and requests action 2. */
    void fn_80175F18();

    /* The current action (inferred: fn_80174590 stores the actions it creates here). */
    /* 0x00 */ boost::shared_ptr<StageAction::IAction> m_action;
    /* The number of the running action: fn_80174590 copies the request here. */
    /* 0x08 */ s32 field_0x8;
    /* The number of the requested action; 0 when there is no request. */
    /* 0x0C */ s32 field_0xC;
    /* Written and read only outside Game/StageAction.cpp; meaning unknown. */
    /* 0x10 */ s32 field_0x10;
    /* While it is set, fn_80175EEC ignores requests whose flag is false. */
    /* 0x14 */ bool field_0x14;
    /* Cleared by fn_80174590 for actions 1, 2, 7 and 8. */
    /* 0x15 */ u8 field_0x15[2];
    /* One byte per action number: for actions 6, 10 and 16, fn_80174590 sets the byte before it
     * releases the current action and allocates the new one. fn_80175EEC and the request in
     * fn_80174504 and fn_80175F18 ignore an action whose byte is set. fn_80174590 keeps the request
     * while the byte of 0 is set. */
    /* 0x17 */ bool field_0x17[17];

  private:
    /* Only CreateStatic<UnkManager_80074470>::Create() (called by fn_80074470) constructs the
     * manager, once, in its zero-filled static storage: the constructor sets only m_action,
     * field_0x8 and field_0x14 and leaves field_0xC, field_0x10, field_0x15 and field_0x17 to that
     * zero fill. */
    UnkManager_80074470();
    friend UnkManager_80074470 *fn_80074470(void);
    friend class Sonicteam::System::CreateStatic<UnkManager_80074470>;

    /* Safeguards: the original copy behaviour is not established. */
    UnkManager_80074470(const UnkManager_80074470 &);
    UnkManager_80074470 &operator=(const UnkManager_80074470 &);
};
CHECK_SIZEOF(UnkManager_80074470, 0x28);

#endif
