#ifndef GAME_UNKMANAGER_80078C88_H
#define GAME_UNKMANAGER_80078C88_H

#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct UnkManagerImpl_8027AC84;

/* The object that fn_80078C88 returns (placeholder class name; the original class is unknown): a
 * static object (at 0x805EE37C in the USA release, GUPE8P) that the function constructs
 * (0x8027AC3C) on the first call, registering its destructor (0x8027AB5C), and caches in a static
 * pointer. Owns a 20-entry character .one archive table via boost::scoped_ptr. Method names are
 * inferred from their bodies. */
class UnkManager_80078C88 {
  public:
    UnkManager_80078C88();
    ~UnkManager_80078C88();

    /* True when fn_80012408 returns 3 for fn_800122D4's result and GetResourceKey(index). */
    bool IsLoaded(int index);
    /* Decrement (Release, 0x8027AA4C) or increment (AddRef, 0x8027AA78) the reference count of
     * entry index, releasing or creating its ResourceOneFile as needed. */
    void Release(int index);
    void AddRef(int index);
    /* Load (0x8027AA20) or unload (0x8027A9F4) entry index if its loaded flag is clear/set, or
     * unload all 20 entries (UnloadAll, 0x8027A9A8). */
    void Load(int index);
    void Unload(int index);
    void UnloadAll();
    /* Returns the word at 0x4 of entry index, which callers pass to fn_80012700 and fn_80012510
     * as the resource key (behaviour from its body). */
    int GetResourceKey(int index);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkManagerImpl_8027AC84> m_impl;
};
CHECK_SIZEOF(UnkManager_80078C88, 0x4);

extern "C" {
UnkManager_80078C88 *fn_80078C88(void);
/* Maps a character kind index (0..19) to its entry index in UnkManager_80078C88 (0x8027A994). */
int fn_8027A994(int kind);
}

#endif
