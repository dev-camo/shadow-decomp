/* Rumble and OS sound-mode option helpers (placeholder file name; original TU name unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 */
#include "Game/UnkSoundManager_80053164.h"
#include <dolphin/os.h>
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkRumbleOption_80305AD8 {
    /* 0x0 */ u8 enabled;
    /* 0x1 */ u8 field_0x1;
    /* 0x2 */ u8 field_0x2;
};
CHECK_SIZEOF(UnkRumbleOption_80305AD8, 0x3);

struct UnkSoundModeOption_80305B34 {
    /* 0x0 */ s32 mode; /* 0 = stereo, 1 = mono (inferred from OSGetSoundMode/OSSetSoundMode) */
};
CHECK_SIZEOF(UnkSoundModeOption_80305B34, 0x4);

extern "C" {
void *fn_80177F38(void);
void fn_8034B390(void *arg0);

/* When mode differs from self->mode, stores mode in self->mode, passes OS_SOUND_MODE_MONO to
 * OSSetSoundMode only when mode == 1 (and OS_SOUND_MODE_STEREO for any other value), and forwards
 * the original stored mode value to fn_801D4D0C(UnkSoundManagerSingleton_80053164::Instance(),
 * self->mode). Requires a non-null self, and on the change path requires a live sound manager from
 * UnkSoundManagerSingleton_80053164::Instance() (fn_801D4D0C dereferences the manager without a
 * null check; behaviour inferred). */
void fn_80305B88(UnkSoundModeOption_80305B34 *self, s32 mode) {
    if (mode != self->mode) {
        self->mode = mode;
        if (mode == 1) {
            OSSetSoundMode(OS_SOUND_MODE_MONO);
        } else {
            OSSetSoundMode(OS_SOUND_MODE_STEREO);
        }
        fn_801D4D0C(UnkSoundManagerSingleton_80053164::Instance(), self->mode);
    }
}

/* Initializes self->mode from OSGetSoundMode(): 1 for OS_SOUND_MODE_MONO (0), 0 otherwise (self
 * must be non-null; behaviour inferred). */
void fn_80305B34(UnkSoundModeOption_80305B34 *self) {
    switch (OSGetSoundMode()) {
    case OS_SOUND_MODE_STEREO:
    default:
        self->mode = 0;
        break;
    case OS_SOUND_MODE_MONO:
        self->mode = 1;
        break;
    }
}

/* Updates self->enabled; when disabling (enabled == 0), stops rumble via fn_8034B390(fn_80177F38())
 * (self must be non-null; behaviour inferred). */
void fn_80305AF0(UnkRumbleOption_80305AD8 *self, u8 enabled) {
    if (self->enabled != enabled) {
        self->enabled = enabled;
        if (self->enabled == 0) {
            fn_8034B390(fn_80177F38());
        }
    }
}

/* Initializes the rumble option: enabled = 1, field_0x1 = 0, field_0x2 = 0 (self must be non-null;
 * behaviour inferred). */
void fn_80305AD8(UnkRumbleOption_80305AD8 *self) {
    self->enabled = 1;
    self->field_0x1 = 0;
    self->field_0x2 = 0;
}
}
