/* Start and end of the motion library (the original file name is unknown; the names are
 * inferred). */
#include "Game/fn_8042_name_registry.h"
#include "Game/fn_80413B30_motion_keys.h"
#include "Game/MotionLib.h"

void MotionLibStartup() {
    MotionPlaybackInit();
    MotionAramStartup();
}

void MotionLibShutdown() {
    MotionAramShutdown();
}
