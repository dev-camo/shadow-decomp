#ifndef GAME_UNKOBJECT_802B7534_H
#define GAME_UNKOBJECT_802B7534_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The object of the pointer at UnkObject_802B7534::field_0x8 (placeholder name after the
 * pointer's destructor copy at USA 0x801E5EBC; nothing else is known). */
class UnkData_801E5EBC;

/* The constructor (USA 0x802B7534) constructs the pointer at 0x8 and stores 1 in the word at 0x0. */
class UnkObject_802B7534 {
  public:
    UnkObject_802B7534();
    void fn_802B7528(int arg);

    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
    /* 0x8 */ boost::shared_ptr<UnkData_801E5EBC> field_0x8;
};
CHECK_SIZEOF(UnkObject_802B7534, 0x10);

#endif
