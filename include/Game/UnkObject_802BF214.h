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

    /* 0x0 */ boost::shared_ptr<UnkMessageData_80049E1C> field_0x0;
    /* 0x8 */ u8 field_0x8[0xC - 0x8];
};
CHECK_SIZEOF(UnkObject_802BF214, 0xC);

#endif
