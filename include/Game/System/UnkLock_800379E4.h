#ifndef GAME_SYSTEM_UNKLOCK_800379E4_H
#define GAME_SYSTEM_UNKLOCK_800379E4_H

#include "Game/System/Singleton.h"
#include "layout_check.h"

/* The object that CollisionManager.cpp's line query acquires (fn_800379DC) before it walks a
 * world and releases (fn_800379E0) afterwards (placeholder name; roles inferred from that use). Its
 * constructor (0x800379E4 in USA (GUPE8P)) and both members are empty functions (only blr) in this
 * release. Only the storage interval is known. The accessor forms the address 0x805EE05C at
 * 0x80021908 and the triangle pool tests the next guard at 0x805EE060. With an empty class the
 * compiler puts that guard three bytes too early. */
class UnkLock_800379E4 {
  public:
    UnkLock_800379E4();
    void fn_800379DC();
    void fn_800379E0();

    /* 0x0 */ unsigned char field_0x0[0x4];
};
CHECK_SIZEOF(UnkLock_800379E4, 0x4);

/* Instance() is defined in CollisionManager.cpp's object (USA (GUPE8P) 0x800218E4), with the
 * object at 0x805EE05C. */
typedef Sonicteam::System::Singleton<UnkLock_800379E4,
                                     Sonicteam::System::CreateStatic<UnkLock_800379E4> >
    UnkLockSingleton;

#endif
