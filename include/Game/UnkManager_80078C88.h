#ifndef GAME_UNKMANAGER_80078C88_H
#define GAME_UNKMANAGER_80078C88_H

#include "Game/Singleton.h"
#include "Game/UnkCharacterId.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct UnkManagerImpl_8027AC84;

/* The singleton manager accessed through UnkManager_80078C88Singleton::Instance() (USA (GUPE8P)
 * 0x80078C88; placeholder class name; the original class is unknown): a static object (at
 * 0x805EE37C in the USA release, GUPE8P) constructed (0x8027AC3C) on first use, registering its
 * destructor (0x8027AB5C), and cached in a static pointer. Owns the character .one archives, one
 * for each of 20 kinds, via boost::scoped_ptr. The North American Xbox release checks the number
 * that selects an archive and prints "invalid kind [%d]", in Japanese, when it is not one of them
 * (0x96150, USA (GUPE8P) 0x8027AA78). Method names are inferred from their bodies.
 *
 * Preconditions: the constructor allocates m_impl without a null check; all member functions below
 * assume m_impl is non-null. The ones with a kind assume that it is in 0..19 without bounds
 * checking (note that fn_8027A994(CHARACTER_NONE) returns 20, which is out of range and must not be
 * passed). */
class UnkManager_80078C88 {
  public:
    UnkManager_80078C88();
    ~UnkManager_80078C88();

    /* True when UnkResourceManager_800122D4::GetLoadState returns 3 for
     * UnkResourceManager_800122D4::Instance's result and GetResourceKey(kind). Requires non-null
     * m_impl and kind in 0..19. */
    bool IsLoaded(int kind);
    /* Decrement (Release, 0x8027AA4C) or increment (AddRef, 0x8027AA78) the reference count of
     * kind's entry, releasing or creating its ResourceOneFile as needed. Require non-null m_impl
     * and kind in 0..19. */
    void Release(int kind);
    void AddRef(int kind);
    /* Load (0x8027AA20) or unload (0x8027A9F4) kind's entry if its loaded flag is clear/set
     * (require non-null m_impl and kind in 0..19), or unload all 20 entries (UnloadAll,
     * 0x8027A9A8; requires non-null m_impl). */
    void Load(int kind);
    void Unload(int kind);
    void UnloadAll();
    /* Returns the word at 0x4 of kind's entry, which callers pass to
     * UnkResourceManager_800122D4::GetData and UnkResourceManager_800122D4::GetCameraMotion as the
     * resource key (behaviour from its body). Requires non-null m_impl and kind in 0..19. */
    int GetResourceKey(int kind);
    /* Maps a character (unchecked) to the kind of its archive (0x8027A994). CHARACTER_NONE maps to
     * 20, which is not a kind and must not be passed to the methods above. */
    static int fn_8027A994(UnkCharacterId character);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkManagerImpl_8027AC84> m_impl;
};
CHECK_SIZEOF(UnkManager_80078C88, 0x4);

typedef Sonicteam::System::Singleton<UnkManager_80078C88,
                                     Sonicteam::System::CreateStatic<UnkManager_80078C88> >
    UnkManager_80078C88Singleton;

#endif
