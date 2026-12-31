#ifndef GAME_PATH_UNKOBJECT_8001C5C8_H
#define GAME_PATH_UNKOBJECT_8001C5C8_H

#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* A class of which the game keeps only the constructor (placeholder name after it, USA (GUPE8P)
 * 0x8001C5C8); what it is for is unknown. The game's startup (CreateSingletons) creates its one
 * instance, and nothing else uses it. The Singleton base is inferred from the copy of its instance
 * pointer in UnkObject_8001C5C8.cpp (0x805EE02C), which does not call the accessor. */
class UnkObject_8001C5C8 : public Sonicteam::System::Singleton<UnkObject_8001C5C8> {
  public:
    UnkObject_8001C5C8();

    /* 0x0 */ u8 field_0x0[0x4]; /* the constructor does not set it */
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u8 field_0x8;
};
CHECK_SIZEOF(UnkObject_8001C5C8, 0xC);

#endif
