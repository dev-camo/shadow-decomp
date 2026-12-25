/* The functions of the option flags and of the sound mode option (placeholder file name).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 */
#include "Game/fn_80305AD8.h"
#include "Game/AudioManager.h"
#include "Game/Vibration.h"
#include <dolphin/os.h>
#include <dolphin/types.h>
#include "layout_check.h"

void SoundModeOption::SetMode(s32 newMode) {
    if (newMode != mode) {
        mode = newMode;
        if (newMode == 1) {
            OSSetSoundMode(OS_SOUND_MODE_MONO);
        } else {
            OSSetSoundMode(OS_SOUND_MODE_STEREO);
        }
        AudioManager::Instance()->ChangeSoundMode(mode);
    }
}

void SoundModeOption::Init() {
    switch (OSGetSoundMode()) {
    case OS_SOUND_MODE_STEREO:
    default:
        mode = 0;
        break;
    case OS_SOUND_MODE_MONO:
        mode = 1;
        break;
    }
}

void OptionFlags::SetRumbleEnabled(bool enable) {
    if (isRumbleEnabled != enable) {
        isRumbleEnabled = enable;
        if (!isRumbleEnabled) {
            Vibration::Manager::Instance()->StopAll();
        }
    }
}

void OptionFlags::Init() {
    isRumbleEnabled = true;
    canSave = false;
    field_0x2 = 0;
}
