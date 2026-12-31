/* The functions of OptionFlags (file name from the class). That they have a file of their own is
 * inferred: SoundModeOption's functions follow here, but in the North American Xbox release
 * (0x258380 and 0x258390) BuildSettings::Init stands between them. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/GameState/OptionFlags.h"
#include "Game/Peripheral/Vibration.h"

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
