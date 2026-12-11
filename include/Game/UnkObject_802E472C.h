#ifndef GAME_UNKOBJECT_802E472C_H
#define GAME_UNKOBJECT_802E472C_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SaveCycle {
class CycleBase;
}

/* An 0x8-byte object that runs a sequence of modes (placeholder name after its constructor,
 * USA 0x802E472C). AdvReal::MemoryCheck::Phase creates it with mode 3, and SaveCycle::CycleTask
 * owns one through a boost::scoped_ptr at 0x28. */
class UnkObject_802E472C {
  public:
    /* Clears the pointer, enters mode through fn_802E3ED4 (USA) and clears the byte that
     * fn_802E4784 returns. */
    UnkObject_802E472C(int mode);
    ~UnkObject_802E472C();

    /* Returns whether there is no current object, that is, the sequence has ended. */
    bool fn_802E3E34();
    /* Calls the current object's virtual function at vtable 0x10, if there is a current object.
     * const is inferred: the original loads the pointer before it saves the link register
     * (USA 0x802E3E4C), which this compiler does for this body when the function is const and
     * not otherwise. */
    void fn_802E3E44() const;
    /* Calls the current object's virtual function at vtable 0xC, if there is a current object,
     * and enters mode 0 through fn_802E3ED4 (USA) when it returns false. */
    void fn_802E3E7C();
    /* Enters mode (see field_0x0). The phases' constructors are in files without source. */
    void fn_802E3ED4(int mode);

    /* The current phase. fn_802E3ED4 returns at once when asked for the current phase's mode;
     * otherwise it releases the current phase and creates SaveCycle::Load::Phase for mode 1,
     * Save::Phase for 2, Check::Phase for 3 and CheckModule::Phase for 8, and none for mode 0 or
     * any other mode. */
    /* 0x0 */ boost::shared_ptr<SaveCycle::CycleBase> field_0x0;
};
CHECK_SIZEOF(UnkObject_802E472C, 0x8);

extern "C" {
/* Get and set a word and a byte of the save cycle (USA .sbss 0x805F070C and 0x805F0708; meanings
 * unknown). The phases call them; the constructor clears the byte. */
s32 fn_802E4774(void);
void fn_802E477C(s32 value);
bool fn_802E4784(void);
void fn_802E478C(bool value);
}

#endif
