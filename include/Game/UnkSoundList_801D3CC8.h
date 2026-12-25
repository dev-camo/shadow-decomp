#ifndef GAME_UNKSOUNDLIST_801D3CC8_H
#define GAME_UNKSOUNDLIST_801D3CC8_H

#include "Game/Singleton.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

/* The list of the sound handles that fn_801D3C38, fn_801D3DC8, fn_801D3E58 and fn_801D3EF0 store
 * (placeholder name). Its one instance is constructed on first use by
 * Sonicteam::System::CreateStatic<UnkSoundList_801D3CC8>::Create (0x801D3CFC), which the accessor
 * Singleton<...>::Instance (USA (GUPE8P) 0x801D3CC8) calls (template use inferred from identical
 * code); AudioLoopManagerTask's Update passes every stored handle to AudioManager::Play each frame.
 * Inheriting from Singleton<...> is inferred from BulletCannon.o's .sbss (USA 0x805EE23C, Japan
 * 0x805EE83C, Europe/Australia 0x805EF2DC), which emits s_instance right after EffectManagerPJS's
 * s_instance even though BulletCannon.cpp never calls Instance(). */
class UnkSoundList_801D3CC8
    : public Sonicteam::System::Singleton<UnkSoundList_801D3CC8,
                                          Sonicteam::System::CreateStatic<UnkSoundList_801D3CC8> > {
  public:
    UnkSoundList_801D3CC8();
    ~UnkSoundList_801D3CC8();

    /* Removes the first stored handle equal to handle (same owner, id and serial) and lowers
     * field_0x10; does nothing when none is equal. Matching workaround: the reference is not const
     * although handle is only read (signature inferred). With a const reference this compiler
     * loads handle's owner once before the loop, while the original loads it in every iteration
     * (0x801D4150). Revisit when a declaration of this function is found. */
    void fn_801D4110(UnkSoundHandle_801D3DC8 &handle);
    /* Stores a copy of handle with the next serial number (field_0x0, then incremented) in its
     * field_0x6, raises field_0x10 and returns the stored copy. If the list node cannot be
     * allocated, prints "Memory allocation failure" to stderr and calls abort. */
    UnkSoundHandle_801D3DC8 fn_801D41F8(const UnkSoundHandle_801D3DC8 &handle);
    /* Passes every stored handle to AudioManager::Play; dt is not used. */
    void fn_801D42B0(float dt);

    /* 0x00 */ u16 field_0x0; /* the next serial number */
    /* 0x04 */ std::list<UnkSoundHandle_801D3DC8> field_0x4;
    /* 0x10 */ u32 field_0x10; /* the number of stored handles */

  private:
    /* Copying unrecovered. */
    UnkSoundList_801D3CC8(const UnkSoundList_801D3CC8 &other);
    UnkSoundList_801D3CC8 &operator=(const UnkSoundList_801D3CC8 &other);
};
CHECK_SIZEOF(UnkSoundList_801D3CC8, 0x14);

#endif
