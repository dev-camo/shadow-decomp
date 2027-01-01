#ifndef GAME_MOTION_MOTIONLIB_H
#define GAME_MOTION_MOTIONLIB_H

extern "C" {

/* Start and end of the motion library: the state of the playback and the area in ARAM. The bones
 * have their own two functions (MotionBone.h). All names here are inferred. */
void MotionLibStartup();
void MotionLibShutdown();
}

#endif
