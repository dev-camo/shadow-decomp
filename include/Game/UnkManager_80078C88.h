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
 * destructor (0x8027AB5C), and cached in a static pointer. Owns a 20-entry (indices 0..19)
 * character .one archive table via boost::scoped_ptr. Method names are inferred from their bodies.
 *
 * Preconditions: the constructor allocates m_impl without a null check; all member functions below
 * assume m_impl is non-null. All indexed member functions assume index is in 0..19 without bounds
 * checking (note that fn_8027A994(CHARACTER_NONE) returns 20, which is out of range and must not be
 * passed). */
class UnkManager_80078C88 {
  public:
    UnkManager_80078C88();
    ~UnkManager_80078C88();

    /* True when UnkResourceManager_800122D4::GetLoadState returns 3 for
     * UnkResourceManager_800122D4::Instance's result and GetResourceKey(index). Requires non-null
     * m_impl and index in 0..19. */
    bool IsLoaded(int index);
    /* Decrement (Release, 0x8027AA4C) or increment (AddRef, 0x8027AA78) the reference count of
     * entry index, releasing or creating its ResourceOneFile as needed. Require non-null m_impl
     * and index in 0..19. */
    void Release(int index);
    void AddRef(int index);
    /* Load (0x8027AA20) or unload (0x8027A9F4) entry index if its loaded flag is clear/set
     * (require non-null m_impl and index in 0..19), or unload all 20 entries (UnloadAll,
     * 0x8027A9A8; requires non-null m_impl). */
    void Load(int index);
    void Unload(int index);
    void UnloadAll();
    /* Returns the word at 0x4 of entry index, which callers pass to
     * UnkResourceManager_800122D4::GetData and UnkResourceManager_800122D4::GetChunk as the
     * resource key (behaviour from its body). Requires non-null m_impl and index in 0..19. */
    int GetResourceKey(int index);
    /* Maps a character (unchecked) to a manager entry index (0x8027A994). CHARACTER_NONE maps to
     * 20, which lies outside UnkManager_80078C88's 0..19 table and must not be passed to the
     * indexed manager methods. */
    static int fn_8027A994(UnkCharacterId character);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkManagerImpl_8027AC84> m_impl;
};
CHECK_SIZEOF(UnkManager_80078C88, 0x4);

typedef Sonicteam::System::Singleton<UnkManager_80078C88,
                                     Sonicteam::System::CreateStatic<UnkManager_80078C88> >
    UnkManager_80078C88Singleton;

#endif
