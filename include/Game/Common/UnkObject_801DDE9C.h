#ifndef GAME_COMMON_UNKOBJECT_801DDE9C_H
#define GAME_COMMON_UNKOBJECT_801DDE9C_H

#include "Game/System/Singleton.h"

/* The object that the singleton accessor at USA 0x801E60C4 constructs in place on first use
 * (placeholder name; it has no members). Its constructor (0x801DDE9C) clears the 0x34 bytes at
 * lbl_80583860 in UnkObject_801DDE9C.cpp. */
class UnkObject_801DDE9C : public Sonicteam::System::Singleton<UnkObject_801DDE9C> {
  public:
    UnkObject_801DDE9C();
};

#endif
