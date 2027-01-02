/* Start and end of the motion library (the original file name is unknown; the names are
 * inferred). The PlayStation 2 releases have no ARAM, so MotionLibStartup (SLUS_212.61 0x189870)
 * calls only MotionPlaybackInit and MotionLibShutdown (0x189880) does nothing. */
#ifndef PLATFORM_PS2
#include "Game/Motion/MotionAram.h"
#endif
#include "Game/Motion/MotionCurve.h"
#include "Game/Motion/MotionLib.h"

void MotionLibStartup() {
    MotionPlaybackInit();
#ifndef PLATFORM_PS2
    MotionAramStartup();
#endif
}

void MotionLibShutdown() {
#ifndef PLATFORM_PS2
    MotionAramShutdown();
#endif
}
