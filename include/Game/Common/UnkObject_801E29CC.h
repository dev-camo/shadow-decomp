#ifndef GAME_COMMON_UNKOBJECT_801E29CC_H
#define GAME_COMMON_UNKOBJECT_801E29CC_H

#include <dolphin/types.h>
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* A 0xC-byte object (placeholder name, after its constructor; the original class is unknown).
 * The accessor at USA (GUPE8P) 0x801E606C constructs the only one in static storage and keeps
 * its address in the Singleton pointer that the constructor's file defines (.sbss 0x805EF9E8).
 * That file defining the pointer without calling the accessor is what the Singleton base is
 * inferred from. Only the byte that the constructor clears is mapped. */
class UnkObject_801E29CC
    : public Sonicteam::System::Singleton<UnkObject_801E29CC,
                                          Sonicteam::System::CreateStatic<UnkObject_801E29CC> > {
  public:
    UnkObject_801E29CC();

    /* 0x0 */ u8 field_0x0[0x8];
    /* 0x8 */ u8 field_0x8;
    /* 0x9 */ u8 field_0x9[0xC - 0x9];
};
CHECK_SIZEOF(UnkObject_801E29CC, 0xC);

#endif
