#ifndef GAME_UNKOBJECT_802E472C_H
#define GAME_UNKOBJECT_802E472C_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The polymorphic current state (placeholder name after fn_802E3ED4, which changes it; nothing
 * else is known). fn_802E3ED4 returns at once when asked for the current state's mode; otherwise
 * it releases the current state and allocates a new one for modes 1, 2, 3 and 8, and none for
 * mode 0 or any other mode. */
class UnkState_802E3ED4;

/* An 0x8-byte object that runs a sequence of modes (placeholder name after its constructor,
 * USA 0x802E472C). AdvReal::MemoryCheck::Phase creates it with mode 3. The task built at USA
 * 0x802E3DBC owns one through a pointer wrapper at 0x28: the task's destructor (USA 0x802E3CE4)
 * destroys the wrapper through USA 0x802E3D4C, which passes the object to a helper (USA
 * 0x802E3D98) that calls this class's destructor with the delete flag set. */
class UnkObject_802E472C {
  public:
    /* Clears the pointer, enters mode through fn_802E3ED4 (USA) and clears the byte that
     * fn_802E4784 returns. */
    UnkObject_802E472C(int mode);
    ~UnkObject_802E472C();

    /* Returns whether there is no current object, that is, the sequence has ended. */
    bool fn_802E3E34();
    /* Calls the current object's virtual function at vtable 0x10, if there is a current object. */
    void fn_802E3E44();
    /* Calls the current object's virtual function at vtable 0xC, if there is a current object,
     * and enters mode 0 through fn_802E3ED4 (USA) when it returns false. */
    void fn_802E3E7C();

    /* 0x0 */ boost::shared_ptr<UnkState_802E3ED4> field_0x0;
};
CHECK_SIZEOF(UnkObject_802E472C, 0x8);

extern "C" {
/* Returns the byte that the constructor clears (USA .sbss 0x805F0708; meaning unknown). */
bool fn_802E4784(void);
}

#endif
