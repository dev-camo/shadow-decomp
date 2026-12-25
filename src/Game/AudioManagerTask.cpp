/* Game/AudioManagerTask.cpp (file name inferred from its class, whose type name is
 * AudioManagerTask): the audio manager (UnkSoundManager_80053164) with its 43 sound slots, the task
 * that updates it every frame and the forwarders into Game/IsndADX.cpp. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AudioGCN.h"
#include "Game/AudioManagerTask.h"
#include "Game/IAudio.h"
#include "Game/IsndADX.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/AudioTableUnit.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/IsndCallSE.h"

/* The system sounds that keep playing while the sounds are paused in mode 1 (bit 0 of the
 * manager's field_0x14). */
static const u16 lbl_804D04E0[6] = {0xE000, 0xE001, 0xE002, 0xE003, 0xE004, 0xE005};

/* The system sounds that can still start while bit 1 of the manager's field_0x14 is set. */
static u16 lbl_8053CE00[10] = {0xE000, 0xE001, 0xE002, 0xE003, 0xE004,
                               0xE005, 0xE006, 0xE007, 0xE008, 0xE009};

/* Whether sound id keeps playing while the sounds are paused (name inferred): every sound while
 * bit 0 of field_0x14 is clear, otherwise only the system sounds of lbl_804D04E0. The original
 * expands it at each use and keeps no out-of-line copy. */
static inline bool KeepsPlayingWhilePaused(UnkSoundManager_80053164 *manager, u16 id) {
    if (!manager->field_0x14.Test(0)) {
        return true;
    }
    if ((u32)(id >> 12) != 0xE) {
        return false;
    }
    for (int i = 0; i < 6; i++) {
        if (id == lbl_804D04E0[i]) {
            return true;
        }
    }
    return false;
}

/* Whether sound id may start (name inferred): every sound while bit 1 of field_0x14 is clear,
 * otherwise only the system sounds of lbl_8053CE00. Expanded at each use like the test above. */
static inline bool CanStart(UnkSoundManager_80053164 *manager, u16 id) {
    if (!manager->field_0x14.Test(1)) {
        return true;
    }
    if ((u32)(id >> 12) != 0xE) {
        return false;
    }
    for (int i = 0; i < 10; i++) {
        if (id == lbl_8053CE00[i]) {
            return true;
        }
    }
    return false;
}

/* The pans that fn_801D5300 gives its sound, taking the first two entries in turn. */
static s8 lbl_8053CE14[14] = {-64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64};

/* Reset each slot with its voice index (name inferred). Matching workaround: writing this
 * loop in each caller loads zero twice. Inlining it here copies the zeroed index into the
 * slot offset in all four callers. Revisit when the original reset routine is known. */
static inline void ResetSlots(UnkSoundManager_80053164 *manager) {
    for (int i = 0; i < 43; i++) {
        manager->field_0x4[i].ResetParameter(i);
    }
}

extern "C" {

void fn_801D6858(UnkSoundManager_80053164 *manager) {
    manager->field_0x0 = new AudioGCN();
    IsndADX::Initialize();
    manager->field_0x4 = new IsndCallSE[43];
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    ResetSlots(manager);
}

void fn_801D6760(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x4 != 0) {
        delete[] manager->field_0x4;
        manager->field_0x4 = 0;
    }
    IsndADX::Finalize();
    delete manager->field_0x0;
    manager->field_0x0 = 0;
}

void fn_801D6644(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F2770(0, 0);
        manager->field_0x8 = new AudioTableUnit;
        manager->field_0x8->LoadGroup(-1, 0);
        manager->field_0x8->LoadGroup(-1, 2);
        manager->field_0x8->LoadGroup(-1, 3);
        manager->field_0x8->LoadGroup(-1, 1);
        manager->field_0x8->LoadGroup(-1, 6);
        manager->field_0x8->LoadGroup(-1, 4);
        manager->field_0x8->LoadGroup(-1, 5);
    }
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    ResetSlots(manager);
}

void fn_801D658C(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F271C(0);
    }
    if (manager->field_0x8 != 0) {
        manager->field_0x8->ReleaseTable(5);
        manager->field_0x8->ReleaseTable(4);
        manager->field_0x8->ReleaseTable(6);
        manager->field_0x8->ReleaseTable(1);
        manager->field_0x8->ReleaseTable(3);
        manager->field_0x8->ReleaseTable(2);
        manager->field_0x8->ReleaseTable(0);
        delete manager->field_0x8;
        manager->field_0x8 = 0;
    }
}

void fn_801D656C(UnkSoundManager_80053164 *) {
    IsndADX::CreateTask();
}

void fn_801D654C(UnkSoundManager_80053164 *) {
    IsndADX::DestroyTask();
}

void fn_801D6340(UnkSoundManager_80053164 *manager, int stage, int arg2, u8 keepBgm) {
    fn_801D4C5C(manager);
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    ResetSlots(manager);
    if (!keepBgm) {
        IsndADX::BGM_Stop();
    }
    if (manager->field_0x0 != 0 && stage != -1) {
        manager->field_0x0->fn_801F2770(3, arg2);
        manager->field_0x0->fn_801F2770(5, arg2);
        manager->field_0x0->fn_801F2770(4, arg2);
        manager->field_0x0->fn_801F2770(6, arg2);
        manager->field_0x0->fn_801F2770(2, arg2);
        manager->field_0x0->fn_801F2770(1, arg2);
        manager->field_0x0->fn_801F2770(7, arg2);
        manager->field_0x8->LoadGroup(stage, 7);
    }
    manager->field_0x14.Clear();
    manager->field_0x10 = 0;
    manager->field_0x18 = 0.0f;
}

void fn_801D615C(UnkSoundManager_80053164 *manager, u8 keepBgm) {
    fn_801D4C5C(manager);
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    ResetSlots(manager);
    manager->field_0x14.Clear();
    manager->field_0x10 = 0;
    manager->field_0x18 = 0.0f;
    if (!keepBgm) {
        IsndADX::BGM_Stop();
    }
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F271C(7);
        manager->field_0x0->fn_801F271C(1);
        manager->field_0x0->fn_801F271C(2);
        manager->field_0x0->fn_801F271C(6);
        manager->field_0x0->fn_801F271C(4);
        manager->field_0x0->fn_801F271C(5);
        manager->field_0x0->fn_801F271C(3);
    }
    if (manager->field_0x8 != 0) {
        manager->field_0x8->ReleaseTable(7);
    }
}
}

UnkSoundManager_80053164::UnkSoundManager_80053164() {
    field_0x0 = 0;
    field_0xD = 0;
    field_0xC = 0;
}

UnkSoundManager_80053164::~UnkSoundManager_80053164() {}

extern "C" {

void fn_801D6094(UnkSoundManager_80053164 *manager, float dt) {
    manager->field_0x18 -= dt;
    if (manager->field_0x18 <= 0.0f) {
        manager->field_0x18 = 0.0f;
    }
    fn_801D5ED0(manager);
    IsndADX::ExecMain();
}

void fn_801D5ED0(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x8 != 0) {
        manager->field_0x8->ClearUseCounts();
    }
    if (manager->field_0x10 == 2) {
        return;
    }

    IsndCallSE *sound = manager->field_0x4;
    for (int i = 0; i < 43; i++) {
        if (sound->m_entry == 0) {
            sound++;
            continue;
        }

        if (manager->field_0x10 == 1) {
            const u16 id = sound->m_id;
            if (!KeepsPlayingWhilePaused(manager, id)) {
                sound++;
                continue;
            }
        }

        if (manager->field_0x14.Test(1)) {
            const u16 id = sound->m_id;
            if (!CanStart(manager, id) && (sound->m_count > 10 || sound->m_count < 0)) {
                sound->m_count = 10;
            }
        }

        sound->Exec();
        sound++;
    }

    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801D6090();
    }
}

void fn_801D5E98(UnkSoundManager_80053164 *manager, s8 arg1, s8 arg2, u8 arg3, s8 high, s8 low,
                 float arg6) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F266C(arg1, arg2, arg3, high, low, arg6);
    }
}

void fn_801D5E60(UnkSoundManager_80053164 *manager, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F25E8(high, low);
    }
}

void fn_801D5E28(UnkSoundManager_80053164 *manager, s8 pan, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F23C4(pan, high, low);
    }
}

void fn_801D5DF0(UnkSoundManager_80053164 *manager, s8 rear, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F2298(rear, high, low);
    }
}

void fn_801D5DB8(UnkSoundManager_80053164 *manager, s8 volume, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F24A4(volume, high, low);
    }
}

void fn_801D5D80(UnkSoundManager_80053164 *manager, s16 pitch, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F214C(pitch, high, low);
    }
}

void fn_801D5D48(UnkSoundManager_80053164 *manager, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F21F8(high, low);
    }
}

void fn_801D5D10(UnkSoundManager_80053164 *manager, s8 high, s8 low, s8 arg3, s8 arg4) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1F60(high, low, arg3, arg4);
    }
}

IsndCallSE *fn_801D5B74(UnkSoundManager_80053164 *manager, u16 id, u8 priority,
                        const Vector3 *position) {
    IsndCallSE *sound;
    if (!CanStart(manager, id)) {
        return 0;
    }

    if (manager->field_0x8 != 0) {
        SE_TABLE *entry = manager->field_0x8->GetDataFromID(id);
        if (entry == 0) {
            return 0;
        }

        /* Original behaviour: entry is tested for null a second time. */
        if (entry == 0) {
            sound = 0;
        } else if ((entry->flags & SE_TABLE_RANGE_LIMIT) && position != 0 &&
                   GetDistanceFromOffsetVolume(position) > GetRange(entry)) {
            sound = 0;
        } else {
            if (entry->priority == 10) {
                priority = 0;
            } else if (entry->priority > priority) {
                priority = entry->priority + 1;
            } else {
                priority = priority + 1;
            }

            s8 slot = fn_801D5678(manager, entry, priority);
            if (slot < 0) {
                sound = 0;
            } else {
                sound = &manager->field_0x4[slot];
                sound->SetParameterForNew(id, entry, priority);
            }
        }
        return sound;
    }
    return 0;
}

IsndCallSE *fn_801D5A64(UnkSoundManager_80053164 *manager, u16 id, const void *owner) {
    if (!CanStart(manager, id)) {
        return 0;
    }

    IsndCallSE *sounds = manager->field_0x4;
    s8 i;
    s8 found = -1;
    IsndCallSE *sound = sounds;
    for (i = 0; i < 43; sound++, i++) {
        if (sound->m_owner == owner && sound->m_id == id) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    return &sounds[found];
}

/* Matching workaround: declare n with the search variables and initialize it just before
 * each loop. Initializing it at declaration moves the two loop bounds ahead of the
 * candidate indices. Revisit when the original slot search is known.
 * The first search (USA (GUPE8P) 0x801D56DC to 0x801D5768) reads the slot through a pointer to
 * const, and updates gets its value inside the comparison. Without the const 231 of the function's
 * 251 words differ, with a statement of its own for updates 4, and with the count read twice 7. Two
 * const getters of the slot would give the same code, but the PS2 release (SLUS-21261) has no call
 * in this search (0x303054 to 0x3030DC), while it calls the flags' Test further on (0x3032BC). */
s8 fn_801D5678(UnkSoundManager_80053164 *manager, SE_TABLE *entry, u8 priority) {
    if (entry == 0) {
        return -1;
    }

    s8 slot = -1;
    u16 id = entry->id;
    if (entry->flags & SE_TABLE_SEQUENCE) {
        s8 i = manager->field_0xD;
        s8 n;
        const IsndCallSE *sound = &manager->field_0x4[i];
        s8 equal = -1;
        s8 lower = -1;
        u16 count;
        n = 43;
        while (n > 38) {
            if (sound->m_entry == 0) {
                slot = i;
                break;
            }
            u8 level = sound->m_priority;
            if (level < priority) {
                lower = i;
            } else if (priority == level) {
                u16 updates;
                if (equal < 0) {
                    /* Original behaviour: the first slot of equal priority is stored as lower,
                     * so equal stays -1. */
                    count = sound->m_playCount;
                    lower = i;
                } else if (count < (updates = sound->m_playCount)) {
                    equal = i;
                    count = updates;
                }
            }
            i++;
            n--;
            sound++;
            if (i >= 43) {
                i = 38;
                sound = &manager->field_0x4[38];
            }
        }

        if (slot < 0) {
            if (lower > 0) {
                slot = lower;
            } else if (equal > 0) {
                slot = equal;
            } else {
                return -1;
            }
        }
        manager->field_0xD = slot + 1;
        if (manager->field_0xD >= 43) {
            manager->field_0xD = 38;
        }
    } else {
        s8 i = manager->field_0xC;
        IsndCallSE *sound = &manager->field_0x4[i];
        s8 n;
        s8 lower = -1;
        s8 equal = -1;
        u16 count = 0;
        n = 32;
        while (slot < 0 && n > 0) {
            if (sound->m_id == 0) {
                slot = i;
            } else if (sound->m_priority < priority) {
                lower = i;
            } else if (lower < 0 && sound->m_priority == priority) {
                if (equal < 0 || sound->m_playCount > count) {
                    equal = i;
                    count = sound->m_playCount;
                }
            }
            i++;
            n--;
            sound++;
            if (i >= 32) {
                i = 0;
                sound = manager->field_0x4;
            }
        }

        if (slot < 0) {
            if (lower >= 0) {
                slot = lower;
            } else {
                slot = equal;
            }
        }
        manager->field_0xC = slot + 1;
        if (manager->field_0xC >= 32) {
            manager->field_0xC = 0;
        }

        if (slot >= 0) {
            IsndCallSE *replaced = &manager->field_0x4[slot];
            if (manager->field_0x10 == 2) {
                replaced->m_currentVolume = -127;
            } else if (manager->field_0x10 == 1) {
                const u16 replacedId = replaced->m_id;
                if (!KeepsPlayingWhilePaused(manager, replacedId)) {
                    if (KeepsPlayingWhilePaused(manager, id) == true) {
                        replaced->m_currentVolume = -127;
                    }
                }
            }

            s8 low;
            s8 high;
            replaced->GetMidiInfoFromHandle(&high, &low);
            if (replaced->m_pan != 0 || replaced->m_rear != 0) {
                replaced->m_pan = 0;
                replaced->m_rear = 0;
                fn_801D5D48(manager, high, low);
            }
            fn_801D5E60(manager, high, low);
        }
    }
    return slot;
}

bool fn_801D560C(UnkSoundManager_80053164 *manager, u16 id, int arg2, const void *owner) {
    if (id == 0xFFFF) {
        return false;
    }
    IsndCallSE *sound = fn_801D5B74(manager, id, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->RequestStart();
    sound->m_currentVolume = arg2;
    sound->m_owner = owner;
    return true;
}

/* Matching workaround: here and in fn_801D53C4 the original saves the incoming id for
 * startup and zero-extends it in r4 for the sentinel test and owner lookup. Using id
 * throughout moves the extension into r0 before the register saves. Revisit when the
 * original lookup interface is known. */
bool fn_801D54F4(UnkSoundManager_80053164 *manager, u16 id, const Vector3 *position,
                 const void *owner, u16 arg4) {
    const u32 lookupId = id;
    if (lookupId == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        IsndCallSE *sound = fn_801D5A64(manager, lookupId, owner);
        if (sound != 0) {
            fn_801D5288(manager, sound, &arg4);
            sound->SetPosition(position);
            if (sound->IsOutOfRange() == true) {
                return true;
            }
            sound->RenewCount(arg4, 0);
            return true;
        }
    }

    IsndCallSE *sound = fn_801D5B74(manager, id, 0, position);
    if (sound == 0) {
        return false;
    }
    fn_801D5288(manager, sound, &arg4);
    sound->RequestStart();
    sound->InitPosition(arg4, position);
    sound->InitCount(arg4, 0);
    sound->m_owner = owner;
    return true;
}

/* See fn_801D54F4 for the separate lookup ID. */
bool fn_801D53C4(UnkSoundManager_80053164 *manager, u16 id, const Vector3 *position,
                 const void *owner, const u16 arg4, const s8 arg5, const s16 arg6) {
    const u32 lookupId = id;
    if (lookupId == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        IsndCallSE *sound = fn_801D5A64(manager, lookupId, owner);
        if (sound != 0) {
            sound->SetPosition(position);
            sound->m_currentVolume = arg5;
            if (sound->IsOutOfRange() == true) {
                return true;
            }
            sound->RenewCount(arg4, arg6);
            return true;
        }
    }

    IsndCallSE *sound;
    if (arg4 & SE_OPTION_RENEW) {
        sound = fn_801D5B74(manager, id, 1, position);
    } else {
        sound = fn_801D5B74(manager, id, 0, position);
    }
    if (sound == 0) {
        return false;
    }
    sound->RequestStart();
    sound->InitPosition(arg4, position);
    sound->InitCount(arg4, arg6);
    sound->m_currentVolume = arg5;
    sound->m_owner = owner;
    return true;
}

bool fn_801D5300(UnkSoundManager_80053164 *manager) {
    static int s_index = 1; /* name inferred: the table entry to use next */

    if (manager->field_0x18 > 0.0f) {
        return false;
    }
    IsndCallSE *sound = fn_801D5B74(manager, 0xE00B, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->m_flags = SE_FLAG_START | SE_FLAG_STOP | SE_FLAG_CHANGE_PAN;
    sound->m_maxVolume = 0;
    sound->m_volume = 0;
    sound->m_pan = lbl_8053CE14[s_index];
    s_index = s_index == 0 ? 1 : 0;
    manager->field_0x18 = 1.0f / 30.0f;
    return true;
}

void fn_801D5288(UnkSoundManager_80053164 *, IsndCallSE *sound, u16 *option) {
    if (!(*option & SE_OPTION_TABLE)) {
        return;
    }

    if (sound->HasEntryFlag(SE_TABLE_RENEW)) {
        *option |= SE_OPTION_RENEW;
    }
    if (sound->HasEntryFlag(SE_TABLE_POSITION)) {
        *option |= SE_OPTION_POSITION;
    }
}

void fn_801D524C(UnkSoundManager_80053164 *, const char *name) {
    IsndADX::BGM_Play(name);
    fn_801E4F70(UnkObject_800BB74C::Instance(), name);
}

void fn_801D522C(UnkSoundManager_80053164 *) {
    IsndADX::BGM_Stop();
}

void fn_801D520C(UnkSoundManager_80053164 *) {
    IsndADX::ALL_Pause();
}

void fn_801D51EC(UnkSoundManager_80053164 *) {
    IsndADX::ALL_Release();
}

const char *fn_801D51CC(UnkSoundManager_80053164 *) {
    return IsndADX::BGM_GetFileName();
}

void fn_801D51A0(UnkSoundManager_80053164 *, int id, int arg2, int arg3) {
    IsndADX::Serif_Play(id, arg2, arg3);
}

void fn_801D517C(UnkSoundManager_80053164 *, int fid) {
    IsndADX::Serif_StopFile(fid);
}

void fn_801D515C(UnkSoundManager_80053164 *) {
    IsndADX::Serif_AllStop();
}

void fn_801D5138(UnkSoundManager_80053164 *, const char *name) {
    IsndADX::Jingle_Play(name);
}

void fn_801D5118(UnkSoundManager_80053164 *) {
    IsndADX::Jingle_Stop();
}

void fn_801D50F4(UnkSoundManager_80053164 *, const char *name) {
    IsndADX::SubBGM_Play(name);
}

void fn_801D50D4(UnkSoundManager_80053164 *) {
    IsndADX::SubBGM_Stop();
}

void fn_801D4FBC(UnkSoundManager_80053164 *manager, int mode) {
    manager->field_0x14.Set(0);
    manager->field_0x10 = mode;
    for (int i = 0; i < 43; i++) {
        IsndCallSE *sound = &manager->field_0x4[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (manager->field_0x10 != 2) {
            const u16 id = sound->m_id;
            if (KeepsPlayingWhilePaused(manager, id) == true) {
                continue;
            }
        }

        s8 high;
        s8 low;
        sound->GetMidiInfoFromHandle(&high, &low);
        manager->field_0x0->fn_801F20F4(high, low);
    }
}

void fn_801D4EA0(UnkSoundManager_80053164 *manager) {
    for (int i = 0; i < 43; i++) {
        IsndCallSE *sound = &manager->field_0x4[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (manager->field_0x10 != 2) {
            const u16 id = sound->m_id;
            if (KeepsPlayingWhilePaused(manager, id) == true) {
                continue;
            }
        }

        s8 high;
        s8 low;
        sound->GetMidiInfoFromHandle(&high, &low);
        manager->field_0x0->fn_801F20A4(sound->m_currentVolume, high, low);
    }
    manager->field_0x14.Reset(0);
    manager->field_0x10 = 0;
}

void fn_801D4E78(UnkSoundManager_80053164 *manager) {
    manager->field_0x14.Set(1);
}

void fn_801D4E50(UnkSoundManager_80053164 *manager) {
    manager->field_0x14.Reset(1);
}

void fn_801D4E20(UnkSoundManager_80053164 *manager, int arg1) {
    if (arg1 == 0) {
        manager->field_0x14.Set(1);
    }
}

void fn_801D4DF0(UnkSoundManager_80053164 *manager, int arg1) {
    if (arg1 == 0) {
        manager->field_0x14.Reset(1);
    }
}

void fn_801D4D0C(UnkSoundManager_80053164 *manager, int mono) {
    fn_801D4C5C(manager);
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1E9C(mono);
    }
    IsndADX::ChangeSoundMode(mono);
    IsndADX::Reset();
}

void fn_801D4C5C(UnkSoundManager_80053164 *manager) {
    s8 i = 0;
    IsndCallSE *sound = manager->field_0x4;
    for (; i < 43; sound++, i++) {
        sound->m_count = 0;
        sound->m_entry = 0;
        sound->m_flags |= SE_FLAG_STOP;
        if (manager->field_0x10 != 0) {
            sound->m_currentVolume = -128;
        }
        sound->SetStop();
    }
    manager->field_0xC = 0;
    manager->field_0xD = 38;
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F2594();
    }
    manager->field_0x10 = 0;
}

void fn_801D4C38(UnkSoundManager_80053164 *, int volume) {
    IsndADX::BGM_SetVolume(volume);
}

void fn_801D4C18(UnkSoundManager_80053164 *) {
    IsndADX::BGM_ResetVolume();
}
}

AudioManagerTask::AudioManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

AudioManagerTask::~AudioManagerTask() {}

void AudioManagerTask::Update(float dt) {
    fn_801D6094(UnkSoundManagerSingleton_80053164::Instance(), dt);
}

const char *AudioManagerTask::s_name = "AudioManagerTask";
