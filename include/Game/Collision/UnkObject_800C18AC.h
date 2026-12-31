#ifndef GAME_COLLISION_UNKOBJECT_800C18AC_H
#define GAME_COLLISION_UNKOBJECT_800C18AC_H

#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A class of which the game keeps only the constructor (placeholder name after it, USA (GUPE8P)
 * 0x800C18AC); what it is for is unknown. The game's start-up (CreateSingletons) creates its one
 * instance and nothing else uses it. The Singleton base is inferred from the instance pointer: it
 * stands in the data of the constructor's file (0x805EE6A8), which does not use it. */
class UnkObject_800C18AC : public Sonicteam::System::Singleton<UnkObject_800C18AC> {
  public:
    UnkObject_800C18AC();

    /* 0x0 */ u8 field_0x0[0x4]; /* the constructor does not set it */
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u8 field_0x8;
};
CHECK_SIZEOF(UnkObject_800C18AC, 0xC);

#endif
