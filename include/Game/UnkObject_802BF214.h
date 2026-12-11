#ifndef GAME_UNKOBJECT_802BF214_H
#define GAME_UNKOBJECT_802BF214_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkMessageData_80049E1C;

/* The constructor (0x802BF214) constructs the pointer; the word at 0x8 is not touched by it. */
class UnkObject_802BF214 {
  public:
    UnkObject_802BF214();
    /* Both return 1. AdvReal::MemoryCheck::Phase calls them one after the other when the
     * language at 0x58 of lbl_8057D6A0 changes. */
    int fn_802BEF78();
    int fn_802BEFB4();

    /* 0x0 */ boost::shared_ptr<UnkMessageData_80049E1C> field_0x0;
    /* 0x8 */ u8 field_0x8[0xC - 0x8];
};
CHECK_SIZEOF(UnkObject_802BF214, 0xC);

#endif
