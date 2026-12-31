/* Start and end of the motion library (the original file name is unknown; the names are
 * inferred). */
#include "Game/MotionAram.h"
#include "Game/MotionCurve.h"
#include "Game/MotionLib.h"

void MotionLibStartup() {
    MotionPlaybackInit();
    MotionAramStartup();
}

void MotionLibShutdown() {
    MotionAramShutdown();
}
