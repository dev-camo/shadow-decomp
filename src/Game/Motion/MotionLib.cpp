/* Start and end of the motion library (the original file name is unknown; the names are
 * inferred). */
#include "Game/Motion/MotionAram.h"
#include "Game/Motion/MotionCurve.h"
#include "Game/Motion/MotionLib.h"

void MotionLibStartup() {
    MotionPlaybackInit();
    MotionAramStartup();
}

void MotionLibShutdown() {
    MotionAramShutdown();
}
