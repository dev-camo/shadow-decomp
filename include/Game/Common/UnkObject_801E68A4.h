#ifndef GAME_COMMON_UNKOBJECT_801E68A4_H
#define GAME_COMMON_UNKOBJECT_801E68A4_H

#include "Game/System/Singleton.h"
#include "layout_check.h"

/* Placeholder name after the accessor at USA (GUPE8P) 0x801E68A4. Startup takes the
 * address of a one-byte static without calling a constructor. The Singleton base is
 * inferred from the earlier copy of its cached pointer in the pause screen's small BSS. */
class UnkObject_801E68A4
    : public Sonicteam::System::Singleton<UnkObject_801E68A4,
                                          Sonicteam::System::CreateStatic<UnkObject_801E68A4> > {};
CHECK_SIZEOF(UnkObject_801E68A4, 0x1);

#endif
