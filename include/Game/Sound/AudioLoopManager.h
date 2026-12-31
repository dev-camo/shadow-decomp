#ifndef GAME_SOUND_AUDIOLOOPMANAGER_H
#define GAME_SOUND_AUDIOLOOPMANAGER_H

#include "Game/Sound/AudioLoopHandle.h"
#include "Game/System/Singleton.h"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

/* The sound effects that go on until their handle is stopped. AudioLoopManagerTask calls Update
 * every frame. The class has no RTTI; its name is inferred from the one of the task, and the names
 * of its functions and members are inferred too.
 *
 * Its one instance is constructed on first use (USA (GUPE8P) 0x801D3CFC). That it derives from
 * Singleton is shown by BulletCannon.o's .sbss (USA 0x805EE23C, Japan (GUPJ8P) 0x805EE83C, PAL
 * (GUPP8P) 0x805EF2DC): it has s_instance right after EffectManagerPJS's s_instance, although
 * BulletCannon.cpp never calls Instance(). */
class AudioLoopManager : public Sonicteam::System::Singleton<AudioLoopManager> {
  public:
    AudioLoopManager();
    ~AudioLoopManager();

    /* Removes the first stored handle equal to handle, if there is one. Matching workaround: the
     * reference is not const although handle is only read (signature inferred). With a const
     * reference this compiler loads handle's owner once before the loop, while the original loads
     * it in every iteration (0x801D4150). Revisit when a declaration of this function is found. */
    void Remove(AudioLoopHandle &handle);
    /* Stores a copy of handle with the next serial number and returns the copy. If the list node
     * cannot be allocated, prints "Memory allocation failure" to stderr and calls abort. */
    AudioLoopHandle Add(const AudioLoopHandle &handle);
    /* Passes every stored handle to AudioManager::Play; dt is not used. */
    void Update(float dt);

    /* 0x00 */ u16 m_nextSerial;
    /* 0x04 */ std::list<AudioLoopHandle> m_handles;
    /* 0x10 */ u32 m_count; /* the number of stored handles */

  private:
    /* Copying unrecovered. */
    AudioLoopManager(const AudioLoopManager &other);
    AudioLoopManager &operator=(const AudioLoopManager &other);
};
CHECK_SIZEOF(AudioLoopManager, 0x14);

#endif
