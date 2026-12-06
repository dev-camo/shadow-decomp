/* UnkSoundHandle_801D3DC8::fn_801D455C (placeholder names). In the original it belongs to the object
 * of Game/AudioLoopManagerTask.cpp (inferred from placement), after the std::list constructor copy
 * and before the list's remaining template functions; it keeps a unit of its own while that unit
 * does not match. */
#include "Game/Singleton.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkSoundList_801D3CC8.h"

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
