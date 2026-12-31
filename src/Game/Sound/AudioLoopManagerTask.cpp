/* AudioLoopManagerTask.cpp (file name inferred from its class, whose type name is
 * AudioLoopManagerTask): AudioLoopManager with the handles of the sound effects that go on, the
 * task that plays them again every frame, and the functions that start them. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first); each template
 * function the list emits follows the first function that uses it. In the original object
 * AudioLoopHandle::Stop comes after the constructor of the manager, followed by the list's
 * remaining template functions. */
#include "Game/Sound/AudioLoopManagerTask.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioLoopManager.h"
#include "Game/Sound/AudioManager.h"

void AudioLoopHandle::Stop() {
    if (m_owner) {
        AudioLoopManager::Instance()->Remove(*this);
    }

    m_owner = 0;
    m_id = 0;
    m_serial = 0;
    m_option = 0;
    m_volume = 0;
    m_flags = 0;
    m_followedPosition = 0;
    m_position.Clear();
}

AudioLoopManager::AudioLoopManager() {
    m_nextSerial = 0;
    m_count = 0;
    m_handles.clear();
}

AudioLoopManager::~AudioLoopManager() {
    m_count = 0;
}

/* A handle without a position is played with a null position. The handle is read through a
 * reference to const: otherwise the compiler sign-extends the volume in front of each call, while
 * the original passes the byte as it is (USA (GUPE8P) 0x801D4304). */
void AudioLoopManager::Update(float) {
    for (std::list<AudioLoopHandle>::iterator it = m_handles.begin(); it != m_handles.end(); ++it) {
        const AudioLoopHandle &handle = *it;

        if (handle.m_flags & AudioLoopHandle::FLAG_POSITION) {
            if (handle.m_flags & AudioLoopHandle::FLAG_FOLLOW) {
                AudioManager::Instance()->Play(handle.m_id, handle.m_followedPosition,
                                               handle.m_owner, handle.m_option, handle.m_volume, 2);
            } else {
                AudioManager::Instance()->Play(handle.m_id, &handle.m_position, handle.m_owner,
                                               handle.m_option, handle.m_volume, 2);
            }
        } else {
            AudioManager::Instance()->Play(handle.m_id, 0, handle.m_owner, handle.m_option,
                                           handle.m_volume, 2);
        }
    }
}

/* push_back allocates the list node with operator new; when that fails, the list's allocator prints
 * "Memory allocation failure" to stderr and calls abort, so nothing is stored or returned. */
AudioLoopHandle AudioLoopManager::Add(const AudioLoopHandle &handle) {
    AudioLoopHandle entry(handle);
    entry.m_serial = m_nextSerial;
    m_nextSerial++;
    m_handles.push_back(entry);
    m_count++;
    return entry;
}

void AudioLoopManager::Remove(AudioLoopHandle &handle) {
    for (std::list<AudioLoopHandle>::iterator it = m_handles.begin(); it != m_handles.end(); ++it) {
        if (*it == handle) {
            m_handles.erase(it);
            m_count--;
            return;
        }
    }
}

/* Matching workaround: stands in for a function that the linker removed. The copies of the list's
 * clear(), end() and begin() (USA (GUPE8P) 0x801D4048-0x801D4110) stand ahead of Remove, the
 * first remaining function that calls any of them. The compiler puts an inline function's copy
 * behind the first function that calls it, and it generates a file's last function first, so there
 * was a function here that called clear(), which calls the other two. The PS2 release (SLUS-21261),
 * where clear() is expanded, has the copy of end() at the same place (0x3CF840) and those that a
 * loop over the list needs only behind Remove. What else the function did is not known.
 * Revisit if a build that keeps it turns up. */
void UnkDeadStripped_801D4048(AudioLoopManager *manager) {
    manager->m_handles.clear();
}

const char *AudioLoopManagerTask::s_name = "AudioLoopManagerTask";

AudioLoopManagerTask::AudioLoopManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

AudioLoopManagerTask::~AudioLoopManagerTask() {}

void AudioLoopManagerTask::Update(float dt) {
    AudioLoopManager::Instance()->Update(dt);
}

AudioLoopHandle PlayLoop(u16 id, void *owner) {
    AudioLoopHandle handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.m_owner = owner;
    handle.m_id = id;
    handle.m_option |= SE_OPTION_RENEW;
    return AudioLoopManager::Instance()->Add(handle);
}

AudioLoopHandle PlayLoopAt(u16 id, const Vector3 *position, void *owner) {
    AudioLoopHandle handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.m_owner = owner;
    handle.m_id = id;
    handle.m_position = *position;
    handle.m_option |= SE_OPTION_POSITION | SE_OPTION_RENEW;
    handle.m_flags |= AudioLoopHandle::FLAG_POSITION;
    return AudioLoopManager::Instance()->Add(handle);
}

AudioLoopHandle PlayLoopFollowing(u16 id, const Vector3 *position, void *owner) {
    AudioLoopHandle handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.m_owner = owner;
    handle.m_id = id;
    handle.m_followedPosition = position;
    handle.m_option |= SE_OPTION_POSITION | SE_OPTION_RENEW;
    handle.m_flags |= AudioLoopHandle::FLAG_POSITION | AudioLoopHandle::FLAG_FOLLOW;
    return AudioLoopManager::Instance()->Add(handle);
}

AudioLoopHandle PlayLoopFollowingByTable(u16 id, const Vector3 *position, void *owner) {
    AudioLoopHandle handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.m_owner = owner;
    handle.m_id = id;
    handle.m_followedPosition = position;
    handle.m_option |= SE_OPTION_POSITION | SE_OPTION_RENEW | SE_OPTION_TABLE;
    handle.m_flags |= AudioLoopHandle::FLAG_POSITION | AudioLoopHandle::FLAG_FOLLOW;
    return AudioLoopManager::Instance()->Add(handle);
}
