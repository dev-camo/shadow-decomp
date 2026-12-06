/* Game/AudioManagerTask.cpp (file name inferred from its class, whose type name is
 * AudioManagerTask): the audio manager (UnkSoundManager_80053164) with its 43 sound slots, the task
 * that updates it every frame and the forwarders into Game/TObjBGM.cpp. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AudioGCN.h"
#include "Game/AudioManagerTask.h"
#include "Game/IAudio.h"
#include "Game/TObjBGM.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkSoundData_801D8890.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkSound_801D9888.h"

/* The system sounds that keep playing while the sounds are paused in mode 1 (bit 0 of the
 * manager's field_0x14). The tests against this table and the next are written out at each use:
 * the original has no out-of-line function for them. */
static const u16 lbl_804D04E0[6] = {0xE000, 0xE001, 0xE002, 0xE003, 0xE004, 0xE005};

/* The system sounds that can still start while bit 1 of the manager's field_0x14 is set. */
static u16 lbl_8053CE00[10] = {0xE000, 0xE001, 0xE002, 0xE003, 0xE004,
                               0xE005, 0xE006, 0xE007, 0xE008, 0xE009};

/* The pans that fn_801D5300 gives its sound, taking the first two entries in turn. */
static s8 lbl_8053CE14[14] = {-64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64};

extern "C" {

/* NonMatching (one instruction): the original sets up the slot offset of the final loop with
 * `mr r31,r30` (a copy of the zeroed index) where this source gives `li r31,0`. fn_801D6644,
 * fn_801D6340 and fn_801D615C end their loops the same way. */
void fn_801D6858(UnkSoundManager_80053164 *manager) {
    manager->field_0x0 = new AudioGCN();
    fn_801D83AC();
    manager->field_0x4 = new UnkSound_801D9888[43];
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    for (int i = 0; i < 43; i++) {
        manager->field_0x4[i].fn_801D9888(i);
    }
}

void fn_801D6760(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x4 != 0) {
        delete[] manager->field_0x4;
        manager->field_0x4 = 0;
    }
    fn_801D830C();
    delete manager->field_0x0;
    manager->field_0x0 = 0;
}

/* NonMatching: the loop residual described at fn_801D6858. */
void fn_801D6644(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F2770(0, 0);
        manager->field_0x8 = new UnkSoundData_801D8890;
        manager->field_0x8->fn_801D8680(-1, 0);
        manager->field_0x8->fn_801D8680(-1, 2);
        manager->field_0x8->fn_801D8680(-1, 3);
        manager->field_0x8->fn_801D8680(-1, 1);
        manager->field_0x8->fn_801D8680(-1, 6);
        manager->field_0x8->fn_801D8680(-1, 4);
        manager->field_0x8->fn_801D8680(-1, 5);
    }
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    for (int i = 0; i < 43; i++) {
        manager->field_0x4[i].fn_801D9888(i);
    }
}

void fn_801D658C(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F271C(0);
    }
    if (manager->field_0x8 != 0) {
        manager->field_0x8->fn_801D8600(5);
        manager->field_0x8->fn_801D8600(4);
        manager->field_0x8->fn_801D8600(6);
        manager->field_0x8->fn_801D8600(1);
        manager->field_0x8->fn_801D8600(3);
        manager->field_0x8->fn_801D8600(2);
        manager->field_0x8->fn_801D8600(0);
        delete manager->field_0x8;
        manager->field_0x8 = 0;
    }
}

void fn_801D656C(UnkSoundManager_80053164 *) {
    fn_801D80AC();
}

void fn_801D654C(UnkSoundManager_80053164 *) {
    fn_801D7FF0();
}

/* NonMatching: the loop residual described at fn_801D6858. */
void fn_801D6340(UnkSoundManager_80053164 *manager, int stage, int arg2, u8 keepBgm) {
    fn_801D4C5C(manager);
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    for (int i = 0; i < 43; i++) {
        manager->field_0x4[i].fn_801D9888(i);
    }
    if (!keepBgm) {
        fn_801D7EAC();
    }
    if (manager->field_0x0 != 0 && stage != -1) {
        manager->field_0x0->fn_801F2770(3, arg2);
        manager->field_0x0->fn_801F2770(5, arg2);
        manager->field_0x0->fn_801F2770(4, arg2);
        manager->field_0x0->fn_801F2770(6, arg2);
        manager->field_0x0->fn_801F2770(2, arg2);
        manager->field_0x0->fn_801F2770(1, arg2);
        manager->field_0x0->fn_801F2770(7, arg2);
        manager->field_0x8->fn_801D8680(stage, 7);
    }
    manager->field_0x14.Clear();
    manager->field_0x10 = 0;
    manager->field_0x18 = 0.0f;
}

/* NonMatching: the loop residual described at fn_801D6858. */
void fn_801D615C(UnkSoundManager_80053164 *manager, u8 keepBgm) {
    fn_801D4C5C(manager);
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1FF4();
    }
    for (int i = 0; i < 43; i++) {
        manager->field_0x4[i].fn_801D9888(i);
    }
    manager->field_0x14.Clear();
    manager->field_0x10 = 0;
    manager->field_0x18 = 0.0f;
    if (!keepBgm) {
        fn_801D7EAC();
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
        manager->field_0x8->fn_801D8600(7);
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
    fn_801D82EC();
}

void fn_801D5ED0(UnkSoundManager_80053164 *manager) {
    if (manager->field_0x8 != 0) {
        manager->field_0x8->fn_801D844C();
    }
    if (manager->field_0x10 == 2) {
        return;
    }

    UnkSound_801D9888 *sound = manager->field_0x4;
    for (int i = 0; i < 43; i++) {
        if (sound->m_entry == 0) {
            sound++;
            continue;
        }

        if (manager->field_0x10 == 1) {
            const u16 id = sound->field_0x12;
            bool allowed;
            if (!manager->field_0x14.Test(0)) {
                allowed = true;
            } else if ((u32)(id >> 12) != 0xE) {
                allowed = false;
            } else {
                for (int j = 0; j < 6; j++) {
                    if (id == lbl_804D04E0[j]) {
                        allowed = true;
                        goto checked1;
                    }
                }
                allowed = false;
            }
        checked1:
            if (!allowed) {
                sound++;
                continue;
            }
        }

        if (manager->field_0x14.Test(1)) {
            const u16 id = sound->field_0x12;
            bool allowed;
            if (!manager->field_0x14.Test(1)) {
                allowed = true;
            } else if ((u32)(id >> 12) != 0xE) {
                allowed = false;
            } else {
                for (int j = 0; j < 10; j++) {
                    if (id == lbl_8053CE00[j]) {
                        allowed = true;
                        goto checked2;
                    }
                }
                allowed = false;
            }
        checked2:
            if (!allowed && (sound->field_0xC > 10 || sound->field_0xC < 0)) {
                sound->field_0xC = 10;
            }
        }

        sound->fn_801D898C();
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

/* Matching workaround: #pragma auto_inline lets the deferred inliner expand this function in
 * fn_801D5678, as the original does, while the out-of-line copy that the other
 * callers use stays (the inline keyword would drop it). Revisit if the unit's inlining flags
 * change. */
#pragma auto_inline on
void fn_801D5E60(UnkSoundManager_80053164 *manager, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F25E8(high, low);
    }
}
#pragma auto_inline reset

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

/* Matching workaround: #pragma auto_inline lets the deferred inliner expand this function in
 * fn_801D5678, as the original does, while the out-of-line copy that the other
 * callers use stays (the inline keyword would drop it). Revisit if the unit's inlining flags
 * change. */
#pragma auto_inline on
void fn_801D5D48(UnkSoundManager_80053164 *manager, s8 high, s8 low) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F21F8(high, low);
    }
}
#pragma auto_inline reset

void fn_801D5D10(UnkSoundManager_80053164 *manager, s8 high, s8 low, s8 arg3, s8 arg4) {
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F1F60(high, low, arg3, arg4);
    }
}

UnkSound_801D9888 *fn_801D5B74(UnkSoundManager_80053164 *manager, u16 id, u8 priority,
                               const Fn8040Vector3 *position) {
    UnkSound_801D9888 *sound;
    bool allowed;
    if (!manager->field_0x14.Test(1)) {
        allowed = true;
    } else if ((u32)(id >> 12) != 0xE) {
        allowed = false;
    } else {
        for (int i = 0; i < 10; i++) {
            if (id == lbl_8053CE00[i]) {
                allowed = true;
                goto checked;
            }
        }
        allowed = false;
    }
checked:
    if (!allowed) {
        return 0;
    }

    if (manager->field_0x8 != 0) {
        UnkSoundEntry_801D852C *entry = manager->field_0x8->fn_801D852C(id);
        if (entry == 0) {
            return 0;
        }

        /* Original behaviour: entry is tested for null a second time. */
        if (entry == 0) {
            sound = 0;
        } else if ((entry->field_0xE & 0x10) && position != 0 &&
                   fn_801D9964(position) > entry->fn_801D9BCC()) {
            sound = 0;
        } else {
            if (entry->field_0xF == 10) {
                priority = 0;
            } else if (entry->field_0xF > priority) {
                priority = entry->field_0xF + 1;
            } else {
                priority = priority + 1;
            }

            s8 slot = fn_801D5678(manager, entry, priority);
            if (slot < 0) {
                sound = 0;
            } else {
                sound = &manager->field_0x4[slot];
                sound->fn_801D978C(id, entry, priority);
            }
        }
        return sound;
    }
    return 0;
}

UnkSound_801D9888 *fn_801D5A64(UnkSoundManager_80053164 *manager, u16 id, const void *owner) {
    bool allowed;
    if (!manager->field_0x14.Test(1)) {
        allowed = true;
    } else if ((u32)(id >> 12) != 0xE) {
        allowed = false;
    } else {
        for (int j = 0; j < 10; j++) {
            if (id == lbl_8053CE00[j]) {
                allowed = true;
                goto checked;
            }
        }
        allowed = false;
    }
checked:
    if (!allowed) {
        return 0;
    }

    UnkSound_801D9888 *sounds = manager->field_0x4;
    s8 i;
    s8 found = -1;
    UnkSound_801D9888 *sound = sounds;
    for (i = 0; i < 43; sound++, i++) {
        if (sound->field_0x18 == owner && sound->field_0x12 == id) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    return &sounds[found];
}

/* NonMatching (scheduling and registers in the slot searches): the original loads -1, -1 and 43
 * (-1, -1, 0 and 32 in the second search) in a different order, and in the first search keeps
 * priority in r4 where this source uses r3, which also changes the registers of its priority tests
 * and count comparison. */
s8 fn_801D5678(UnkSoundManager_80053164 *manager, UnkSoundEntry_801D852C *entry, u8 priority) {
    if (entry == 0) {
        return -1;
    }

    s8 slot = -1;
    u16 id = entry->field_0x4;
    if (entry->field_0xE & 0x2) {
        s8 i = manager->field_0xD;
        s8 n = 43;
        UnkSound_801D9888 *sound = &manager->field_0x4[i];
        s8 equal = -1;
        s8 lower = -1;
        u16 count;
        while (n > 38) {
            if (sound->m_entry == 0) {
                slot = i;
                break;
            }
            const u8 level = sound->field_0x3;
            if (level < priority) {
                lower = i;
            } else if (priority == level) {
                if (equal < 0) {
                    /* Original behaviour: the first slot of equal priority is stored as lower,
                     * so equal stays -1. */
                    count = sound->field_0x10;
                    lower = i;
                } else if (count < sound->field_0x10) {
                    equal = i;
                    count = sound->field_0x10;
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
        UnkSound_801D9888 *sound = &manager->field_0x4[i];
        s8 n = 32;
        s8 lower = -1;
        s8 equal = -1;
        u16 count = 0;
        while (slot < 0 && n > 0) {
            if (sound->field_0x12 == 0) {
                slot = i;
            } else if (sound->field_0x3 < priority) {
                lower = i;
            } else if (lower < 0 && sound->field_0x3 == priority) {
                if (equal < 0 || sound->field_0x10 > count) {
                    equal = i;
                    count = sound->field_0x10;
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
            UnkSound_801D9888 *replaced = &manager->field_0x4[slot];
            if (manager->field_0x10 == 2) {
                replaced->field_0x6 = -127;
            } else if (manager->field_0x10 == 1) {
                const u16 replacedId = replaced->field_0x12;
                bool replacedAllowed;
                if (!manager->field_0x14.Test(0)) {
                    replacedAllowed = true;
                } else if ((u32)(replacedId >> 12) != 0xE) {
                    replacedAllowed = false;
                } else {
                    for (int j = 0; j < 6; j++) {
                        if (replacedId == lbl_804D04E0[j]) {
                            replacedAllowed = true;
                            goto checked3;
                        }
                    }
                    replacedAllowed = false;
                }
            checked3:
                if (!replacedAllowed) {
                    bool allowed;
                    if (!manager->field_0x14.Test(0)) {
                        allowed = true;
                    } else if ((u32)(id >> 12) != 0xE) {
                        allowed = false;
                    } else {
                        for (int j = 0; j < 6; j++) {
                            if (id == lbl_804D04E0[j]) {
                                allowed = true;
                                goto checked4;
                            }
                        }
                        allowed = false;
                    }
                checked4:
                    if (allowed == true) {
                        replaced->field_0x6 = -127;
                    }
                }
            }

            s8 low;
            s8 high;
            replaced->fn_801D984C(&high, &low);
            if (replaced->field_0x4 != 0 || replaced->field_0x5 != 0) {
                replaced->field_0x4 = 0;
                replaced->field_0x5 = 0;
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
    UnkSound_801D9888 *sound = fn_801D5B74(manager, id, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->fn_801D9780();
    sound->field_0x6 = arg2;
    sound->field_0x18 = owner;
    return true;
}

/* NonMatching (two instructions): the original zero-extends id into r4 after saving it
 * (`mr r28,r4; clrlwi r4,r4,16`), tests that copy and passes it on to fn_801D5A64; this source
 * zero-extends into r0 before the register saves. fn_801D53C4 has the same residual. */
bool fn_801D54F4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position,
                 const void *owner, u16 arg4) {
    if (id == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        UnkSound_801D9888 *sound = fn_801D5A64(manager, id, owner);
        if (sound != 0) {
            fn_801D5288(manager, sound, &arg4);
            sound->fn_801D956C(position);
            if (sound->fn_801D9608() == true) {
                return true;
            }
            sound->fn_801D95A4(arg4, 0);
            return true;
        }
    }

    UnkSound_801D9888 *sound = fn_801D5B74(manager, id, 0, position);
    if (sound == 0) {
        return false;
    }
    fn_801D5288(manager, sound, &arg4);
    sound->fn_801D9780();
    sound->fn_801D9688(arg4, position);
    sound->fn_801D9714(arg4, 0);
    sound->field_0x18 = owner;
    return true;
}

/* NonMatching: the id residual described at fn_801D54F4. */
bool fn_801D53C4(UnkSoundManager_80053164 *manager, u16 id, const Fn8040Vector3 *position,
                 const void *owner, const u16 arg4, int arg5, const s16 arg6) {
    if (id == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        UnkSound_801D9888 *sound = fn_801D5A64(manager, id, owner);
        if (sound != 0) {
            sound->fn_801D956C(position);
            sound->field_0x6 = arg5;
            if (sound->fn_801D9608() == true) {
                return true;
            }
            sound->fn_801D95A4(arg4, arg6);
            return true;
        }
    }

    UnkSound_801D9888 *sound;
    if (arg4 & 2) {
        sound = fn_801D5B74(manager, id, 1, position);
    } else {
        sound = fn_801D5B74(manager, id, 0, position);
    }
    if (sound == 0) {
        return false;
    }
    sound->fn_801D9780();
    sound->fn_801D9688(arg4, position);
    sound->fn_801D9714(arg4, arg6);
    sound->field_0x6 = arg5;
    sound->field_0x18 = owner;
    return true;
}

bool fn_801D5300(UnkSoundManager_80053164 *manager) {
    static int s_index = 1; /* name inferred: the table entry to use next */

    if (manager->field_0x18 > 0.0f) {
        return false;
    }
    UnkSound_801D9888 *sound = fn_801D5B74(manager, 0xE00B, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->field_0x14 = 0x85;
    sound->field_0x8 = 0;
    sound->field_0x7 = 0;
    sound->field_0x4 = lbl_8053CE14[s_index];
    s_index = s_index == 0 ? 1 : 0;
    manager->field_0x18 = 1.0f / 30.0f;
    return true;
}

void fn_801D5288(UnkSoundManager_80053164 *, UnkSound_801D9888 *sound, u16 *flags) {
    if (!(*flags & 0x40)) {
        return;
    }

    bool flag1 = false;
    if (sound->m_entry != 0 && (sound->m_entry->field_0xE & 0x1)) {
        flag1 = true;
    }
    if (flag1) {
        *flags |= 0x2;
    }

    bool flag4 = false;
    if (sound->m_entry != 0 && (sound->m_entry->field_0xE & 0x4)) {
        flag4 = true;
    }
    if (flag4) {
        *flags |= 0x1;
    }
}

void fn_801D524C(UnkSoundManager_80053164 *, const char *name) {
    fn_801D7F2C(name);
    fn_801E4F70(fn_800BB74C(), name);
}

void fn_801D522C(UnkSoundManager_80053164 *) {
    fn_801D7EAC();
}

void fn_801D520C(UnkSoundManager_80053164 *) {
    fn_801D7CB8();
}

void fn_801D51EC(UnkSoundManager_80053164 *) {
    fn_801D7BE0();
}

const char *fn_801D51CC(UnkSoundManager_80053164 *) {
    return fn_801D7ED8();
}

void fn_801D51A0(UnkSoundManager_80053164 *, int id, s8 arg2, int arg3) {
    fn_801D7A50(id, arg2, arg3);
}

void fn_801D517C(UnkSoundManager_80053164 *, int fid) {
    fn_801D7830(fid);
}

void fn_801D515C(UnkSoundManager_80053164 *) {
    fn_801D77AC();
}

void fn_801D5138(UnkSoundManager_80053164 *, const char *name) {
    fn_801D7E10(name);
}

void fn_801D5118(UnkSoundManager_80053164 *) {
    fn_801D7DA0();
}

void fn_801D50F4(UnkSoundManager_80053164 *, const char *name) {
    fn_801D75B0(name);
}

void fn_801D50D4(UnkSoundManager_80053164 *) {
    fn_801D756C();
}

void fn_801D4FBC(UnkSoundManager_80053164 *manager, int mode) {
    manager->field_0x14.Set(0);
    manager->field_0x10 = mode;
    for (int i = 0; i < 43; i++) {
        UnkSound_801D9888 *sound = &manager->field_0x4[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (manager->field_0x10 != 2) {
            const u16 id = sound->field_0x12;
            bool allowed;
            if (!manager->field_0x14.Test(0)) {
                allowed = true;
            } else if ((u32)(id >> 12) != 0xE) {
                allowed = false;
            } else {
                for (int j = 0; j < 6; j++) {
                    if (id == lbl_804D04E0[j]) {
                        allowed = true;
                        goto checked;
                    }
                }
                allowed = false;
            }
        checked:
            if (allowed == true) {
                continue;
            }
        }

        s8 high;
        s8 low;
        sound->fn_801D984C(&high, &low);
        manager->field_0x0->fn_801F20F4(high, low);
    }
}

void fn_801D4EA0(UnkSoundManager_80053164 *manager) {
    for (int i = 0; i < 43; i++) {
        UnkSound_801D9888 *sound = &manager->field_0x4[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (manager->field_0x10 != 2) {
            const u16 id = sound->field_0x12;
            bool allowed;
            if (!manager->field_0x14.Test(0)) {
                allowed = true;
            } else if ((u32)(id >> 12) != 0xE) {
                allowed = false;
            } else {
                for (int j = 0; j < 6; j++) {
                    if (id == lbl_804D04E0[j]) {
                        allowed = true;
                        goto checked;
                    }
                }
                allowed = false;
            }
        checked:
            if (allowed == true) {
                continue;
            }
        }

        s8 high;
        s8 low;
        sound->fn_801D984C(&high, &low);
        manager->field_0x0->fn_801F20A4(sound->field_0x6, high, low);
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
    fn_801D763C(mono);
    fn_801D7F74();
}

/* Matching workaround: #pragma auto_inline lets the deferred inliner expand this function in
 * fn_801D4D0C, fn_801D615C and fn_801D6340, as the original does, while the out-of-line copy that the other
 * callers use stays (the inline keyword would drop it). Revisit if the unit's inlining flags
 * change. */
#pragma auto_inline on
void fn_801D4C5C(UnkSoundManager_80053164 *manager) {
    s8 i = 0;
    UnkSound_801D9888 *sound = manager->field_0x4;
    for (; i < 43; sound++, i++) {
        sound->field_0xC = 0;
        sound->m_entry = 0;
        sound->field_0x14 |= 0x4;
        if (manager->field_0x10 != 0) {
            sound->field_0x6 = -128;
        }
        sound->fn_801D88EC();
    }
    manager->field_0xC = 0;
    manager->field_0xD = 38;
    if (manager->field_0x0 != 0) {
        manager->field_0x0->fn_801F2594();
    }
    manager->field_0x10 = 0;
}
#pragma auto_inline reset

void fn_801D4C38(UnkSoundManager_80053164 *, int volume) {
    fn_801D7544(volume);
}

void fn_801D4C18(UnkSoundManager_80053164 *) {
    fn_801D7500();
}
}

AudioManagerTask::AudioManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    m_flags |= 0x100;
}

AudioManagerTask::~AudioManagerTask() {}

void AudioManagerTask::Update(float dt) {
    fn_801D6094(fn_80053164(), dt);
}

const char *AudioManagerTask::s_name = "AudioManagerTask";
