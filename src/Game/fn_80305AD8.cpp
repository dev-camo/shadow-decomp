/* Rumble and OS sound-mode option helpers (placeholder file name; original TU name unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 */
#include "Game/fn_80305AD8.h"
#include "Game/AudioManager.h"
#include "Game/Vibration.h"
#include <dolphin/os.h>
#include <dolphin/types.h>
#include "layout_check.h"

extern "C" {
/* When mode differs from self->mode, stores it there, sets the console's sound mode
 * (OS_SOUND_MODE_MONO for mode 1, OS_SOUND_MODE_STEREO for any other value) and passes mode on to
 * AudioManager::ChangeSoundMode (behaviour inferred). */
void fn_80305B88(UnkSoundModeOption_80305B34 *self, s32 mode) {
    if (mode != self->mode) {
        self->mode = mode;
        if (mode == 1) {
            OSSetSoundMode(OS_SOUND_MODE_MONO);
        } else {
            OSSetSoundMode(OS_SOUND_MODE_STEREO);
        }
        AudioManager::Instance()->ChangeSoundMode(self->mode);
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

/* Updates self->enabled; when disabling (enabled == 0), stops rumble via Vibration::Manager::StopAll
 * (self must be non-null; behaviour inferred). */
void fn_80305AF0(UnkRumbleOption_80305AD8 *self, bool enabled) {
    if (self->enabled != enabled) {
        self->enabled = enabled;
        if (self->enabled == 0) {
            Vibration::Manager::Instance()->StopAll();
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
