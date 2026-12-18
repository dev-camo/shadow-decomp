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
 * none is equal), then clears every field but the position copy, which fn_8040CE60 resets. */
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
    fn_8040CE60(&field_0xC);
}

/* Matching workaround: auto_inline around this constructor. The original keeps
 * CreateStatic<UnkSoundList_801D3CC8>::Create out of line (0x801D3CFC, called by the accessor
 * 0x801D3CC8) and emits this constructor at its definition (0x801D44E4). With the game's flags a
 * plain constructor lets Create expand into the accessor (one 0x6C function instead of 0x34 and
 * 0x58), and an inline constructor keeps Create out of line but emits the constructor as a weak
 * copy right after Create. auto_inline gives both. A tooling constraint, not a claim about the
 * original source; revisit if the original's inline settings for this file are found. */
#pragma auto_inline on
UnkSoundList_801D3CC8::UnkSoundList_801D3CC8() {
    field_0x0 = 0;
    field_0x10 = 0;
    field_0x4.clear();
}
#pragma auto_inline reset

UnkSoundList_801D3CC8::~UnkSoundList_801D3CC8() {
    field_0x10 = 0;
}

/* Bit 0x1 of a handle's field_0xB selects a position, and bit 0x4 the kept pointer over the copy;
 * a handle without bit 0x1 is passed with a null position. */
void UnkSoundList_801D3CC8::fn_801D42B0(float) {
    for (std::list<UnkSoundHandle_801D3DC8>::iterator it = field_0x4.begin(); it != field_0x4.end();
         ++it) {
        if (it->field_0xB & 1) {
            if (it->field_0xB & 4) {
                fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), it->field_0x4,
                            it->field_0x18, it->field_0x0, it->field_0x8, it->field_0xA, 2);
            } else {
                fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), it->field_0x4,
                            &it->field_0xC, it->field_0x0, it->field_0x8, it->field_0xA, 2);
            }
        } else {
            fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), it->field_0x4, 0,
                        it->field_0x0, it->field_0x8, it->field_0xA, 2);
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

const char *AudioLoopManagerTask::s_name = "AudioLoopManagerTask";

AudioLoopManagerTask::AudioLoopManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    m_flags |= 0x100;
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

UnkSoundHandle_801D3DC8 fn_801D3E58(u16 id, const Fn8040Vector3 *position, void *owner) {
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

UnkSoundHandle_801D3DC8 fn_801D3DC8(u16 id, const Fn8040Vector3 *position, void *owner) {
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

UnkSoundHandle_801D3DC8 fn_801D3C38(u16 id, const Fn8040Vector3 *position, void *owner) {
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
