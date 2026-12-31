#ifndef GAME_COMMON_CHARACTERRESOURCEMANAGER_H
#define GAME_COMMON_CHARACTERRESOURCEMANAGER_H

#include "Game/System/Singleton.h"
#include "Game/Common/CharacterId.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* Singleton manager for character .one archives, accessed through
 * CharacterResourceManagerSingleton::Instance() (USA (GUPE8P) 0x80078C88; class, enum, method
 * and file names inferred). A static instance (0x805EE37C in USA) is constructed on first use
 * (0x8027AC3C), registers its destructor (0x8027AB5C), and owns 20 archive entries via
 * boost::scoped_ptr<Impl>. The North American Xbox release checks the kind index in
 * GetResourceKey (0x95F00), AddRef (0x96150) and Release (0x96190), printing "invalid kind [%d]"
 * in Japanese on out-of-range values; PS2 (SLUS-21261) passes and stores Kind as a 1-byte enum
 * (0x54EA90, 0x54EB00..0x54EC24, 0x54ED88, 0x54EEFC, and the 20-byte table at 0x7CF1C0).
 *
 * Preconditions: the constructor allocates m_impl without a null check; all member functions below
 * assume m_impl is non-null. Methods taking a Kind assume 0 <= kind < KIND_COUNT without bounds
 * checking (GetKind(CHARACTER_NONE) returns KIND_COUNT, which is out of range and must not be
 * passed). */
class CharacterResourceManager {
  public:
    /* Archive indices matching the 20 .one files in character/ (names inferred from the filenames
     * and CharacterId; 1-byte enum in SLUS-21261). */
    enum Kind {
        KIND_SONIC,
        KIND_TAILS,
        KIND_KNUCKLES,
        KIND_AMY,
        KIND_ROUGE,
        KIND_OMEGA,
        KIND_VECTOR,
        KIND_ESPIO,
        KIND_MARIA,
        KIND_CHARMY,
        KIND_EGG_MONITOR,
        KIND_DOOMS_EYE,
        KIND_SHADOW,
        KIND_ESHADOW,
        KIND_SUPER_SHADOW,
        KIND_2P_YELLOW,
        KIND_2P_GUN_PINK,
        KIND_2P_GUN_BLUE,
        KIND_2P_CANNON_ORANGE,
        KIND_2P_CANNON_GREEN,
        KIND_COUNT
    };

    CharacterResourceManager();
    ~CharacterResourceManager();

    /* True when ResourceManager::GetLoadState returns LOAD_FINISHED for
     * ResourceManager::Instance()'s result and GetResourceKey(kind). Requires non-null m_impl and
     * 0 <= kind < KIND_COUNT. */
    bool IsLoaded(Kind kind);
    /* Decrement (Release, 0x8027AA4C) or increment (AddRef, 0x8027AA78) the reference count of
     * kind's entry, removing or registering its ResourceOneFile as needed. Require non-null m_impl
     * and 0 <= kind < KIND_COUNT. */
    void Release(Kind kind);
    void AddRef(Kind kind);
    /* Load (0x8027AA20) or unload (0x8027A9F4) kind's entry if its loaded flag is clear/set
     * (require non-null m_impl and 0 <= kind < KIND_COUNT), or unload all 20 entries (UnloadAll,
     * 0x8027A9A8; requires non-null m_impl). */
    void Load(Kind kind);
    void Unload(Kind kind);
    void UnloadAll();
    /* Returns the resource key at +0x4 of kind's entry, which callers pass to
     * ResourceManager::GetData and ResourceManager::GetCameraMotion (behaviour from its body).
     * Requires non-null m_impl and 0 <= kind < KIND_COUNT. */
    int GetResourceKey(Kind kind);
    /* Maps a character (unchecked) to its archive kind (0x8027A994; Xbox 0x95EF0, PS2 0x54EA90).
     * CHARACTER_NONE maps to KIND_COUNT, which must not be passed to the methods above. */
    static Kind GetKind(CharacterId character);

  private:
    struct Entry;
    struct Impl;

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(CharacterResourceManager, 0x4);

typedef Sonicteam::System::Singleton<CharacterResourceManager,
                                     Sonicteam::System::CreateStatic<CharacterResourceManager> >
    CharacterResourceManagerSingleton;

#endif
