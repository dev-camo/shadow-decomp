/* The functions of SoundModeOption (file name from the class). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/GameState/SoundModeOption.h"
#include "Game/Sound/AudioManager.h"
#include <dolphin/os.h>

void SoundModeOption::SetMode(SoundMode newMode) {
    if (newMode != mode) {
        mode = newMode;
        if (newMode == SOUND_MODE_MONO) {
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
        mode = SOUND_MODE_STEREO;
        break;
    case OS_SOUND_MODE_MONO:
        mode = SOUND_MODE_MONO;
        break;
    }
}
