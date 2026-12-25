/* The functions of SoundModeOption (file name from the class). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/SoundModeOption.h"
#include "Game/AudioManager.h"
#include <dolphin/os.h>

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
