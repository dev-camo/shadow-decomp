/* Game/AudioLoopManagerTask.cpp (file name inferred from its class, whose type name is
 * AudioLoopManagerTask): the list of sound handles (UnkSoundList_801D3CC8), the task that passes
 * them to the sound manager every frame, and the functions that store handles in the list.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first); each template function the list emits follows the first function that uses it. In the
 * original object UnkSoundHandle_801D3DC8::fn_801D455C comes after the list's constructor,
 * followed by the list's remaining template functions. */
#include "Game/AudioLoopManagerTask.h"
#include "Game/Singleton.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkSoundList_801D3CC8.h"
#include "Game/UnkSoundManager_80053164.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* Removes the stored handle equal to this one when this one has an owner (nothing is removed when
 * none is equal), then clears every field but the position copy, which Vector3::Clear resets. */
void UnkSoundHandle_801D3DC8::fn_801D455C() {
    if (field_0x0) {
        Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()
            ->fn_801D4110(*this);
    }

    field_0x0 = 0;
    field_0x4 = 0;
    field_0x6 = 0;
    field_0x8 = 0;
    field_0xA = 0;
    field_0xB = 0;
    field_0x18 = 0;
    field_0xC.Clear();
}

UnkSoundList_801D3CC8::UnkSoundList_801D3CC8() {
    field_0x0 = 0;
    field_0x10 = 0;
    field_0x4.clear();
}

UnkSoundList_801D3CC8::~UnkSoundList_801D3CC8() {
    field_0x10 = 0;
}

/* Bit 0x1 of a handle's field_0xB selects a position, and bit 0x4 the kept pointer over the copy;
 * a handle without bit 0x1 is passed with a null position. The handle is read through a reference
 * to const: otherwise the compiler sign-extends field_0xA in front of each call, while the original
 * passes the byte as it is (USA (GUPE8P) 0x801D4304). */
void UnkSoundList_801D3CC8::fn_801D42B0(float) {
    for (std::list<UnkSoundHandle_801D3DC8>::iterator it = field_0x4.begin(); it != field_0x4.end();
         ++it) {
        const UnkSoundHandle_801D3DC8 &handle = *it;

        if (handle.field_0xB & 1) {
            if (handle.field_0xB & 4) {
                fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), handle.field_0x4,
                            handle.field_0x18, handle.field_0x0, handle.field_0x8, handle.field_0xA,
                            2);
            } else {
                fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), handle.field_0x4,
                            &handle.field_0xC, handle.field_0x0, handle.field_0x8, handle.field_0xA,
                            2);
            }
        } else {
            fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), handle.field_0x4, 0,
                        handle.field_0x0, handle.field_0x8, handle.field_0xA, 2);
        }
    }
}

/* push_back allocates the list node with operator new; when that fails, the list's allocator prints
 * "Memory allocation failure" to stderr and calls abort, so nothing is stored or returned. */
UnkSoundHandle_801D3DC8 UnkSoundList_801D3CC8::fn_801D41F8(const UnkSoundHandle_801D3DC8 &handle) {
    UnkSoundHandle_801D3DC8 entry(handle);
    entry.field_0x6 = field_0x0;
    field_0x0++;
    field_0x4.push_back(entry);
    field_0x10++;
    return entry;
}

void UnkSoundList_801D3CC8::fn_801D4110(UnkSoundHandle_801D3DC8 &handle) {
    for (std::list<UnkSoundHandle_801D3DC8>::iterator it = field_0x4.begin(); it != field_0x4.end();
         ++it) {
        if (*it == handle) {
            field_0x4.erase(it);
            field_0x10--;
            return;
        }
    }
}

/* Matching workaround: stands in for a function that the linker removed. The copies of the list's
 * clear(), end() and begin() (USA (GUPE8P) 0x801D4048-0x801D4110) stand ahead of fn_801D4110, the
 * first remaining function that calls any of them. The compiler puts an inline function's copy
 * behind the first function that calls it, and it generates a file's last function first, so there
 * was a function here that called clear(), which calls the other two. The PS2 release (SLUS-21261),
 * where clear() is expanded, has the copy of end() at the same place (0x3CF840) and those that a
 * loop over the list needs only behind fn_801D4110. What else the function did is not known.
 * Revisit if a build that keeps it turns up. */
void UnkDeadStripped_801D4048(UnkSoundList_801D3CC8 *list) {
    list->field_0x4.clear();
}

const char *AudioLoopManagerTask::s_name = "AudioLoopManagerTask";

AudioLoopManagerTask::AudioLoopManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

AudioLoopManagerTask::~AudioLoopManagerTask() {}

void AudioLoopManagerTask::Update(float dt) {
    Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()->fn_801D42B0(
        dt);
}

extern "C" {

UnkSoundHandle_801D3DC8 fn_801D3EF0(u16 id, void *owner) {
    UnkSoundHandle_801D3DC8 handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.field_0x0 = owner;
    handle.field_0x4 = id;
    handle.field_0x8 |= 2;
    return Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()
        ->fn_801D41F8(handle);
}

UnkSoundHandle_801D3DC8 fn_801D3E58(u16 id, const Vector3 *position, void *owner) {
    UnkSoundHandle_801D3DC8 handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.field_0x0 = owner;
    handle.field_0x4 = id;
    handle.field_0xC = *position;
    handle.field_0x8 |= 3;
    handle.field_0xB |= 1;
    return Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()
        ->fn_801D41F8(handle);
}

UnkSoundHandle_801D3DC8 fn_801D3DC8(u16 id, const Vector3 *position, void *owner) {
    UnkSoundHandle_801D3DC8 handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.field_0x0 = owner;
    handle.field_0x4 = id;
    handle.field_0x18 = position;
    handle.field_0x8 |= 3;
    handle.field_0xB |= 5;
    return Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()
        ->fn_801D41F8(handle);
}

UnkSoundHandle_801D3DC8 fn_801D3C38(u16 id, const Vector3 *position, void *owner) {
    UnkSoundHandle_801D3DC8 handle;
    if (id == 0xFFFF) {
        return handle;
    }
    handle.field_0x0 = owner;
    handle.field_0x4 = id;
    handle.field_0x18 = position;
    handle.field_0x8 |= 0x43;
    handle.field_0xB |= 5;
    return Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance()
        ->fn_801D41F8(handle);
}
}
