#ifndef GAME_UNKLOCK_800379E4_H
#define GAME_UNKLOCK_800379E4_H

#include "Game/Singleton.h"

/* The object that Game/fn_8001E858.cpp's line query acquires (fn_800379DC) before it walks a
 * world and releases (fn_800379E0) afterwards (placeholder name; roles inferred from that use).
 * Its constructor (0x800379E4 in USA (GUPE8P)) and both members are empty functions (only blr) in
 * this release, and nothing reads a member, so the class declares no data. Its single instance
 * comes from UnkLockSingleton. */
class UnkLock_800379E4 {
  public:
    UnkLock_800379E4();
    void fn_800379DC();
    void fn_800379E0();
};

/* Instance() is defined in Game/fn_8001E858.cpp's object (USA (GUPE8P) 0x800218E4), with the
 * object at 0x805EE05C. */
typedef Sonicteam::System::Singleton<UnkLock_800379E4,
                                     Sonicteam::System::CreateStatic<UnkLock_800379E4> >
    UnkLockSingleton;

#endif
