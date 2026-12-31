#ifndef GAME_MOTION_MOTIONRANGE_H
#define GAME_MOTION_MOTIONRANGE_H

#include "layout_check.h"

/* The frames and the speed with which a player of the motion control plays its motion (names after
 * the original setters stMtnRequestStartFrame, stMtnRequestEndFrame, stMtnRequestFrameSpeed and
 * stMtnRequestCurrentFrame, which store them in MotionPlayer.request). stMtnGetEvent and
 * stMtnGetEventData scale the speed by the factor that stMtnSetSpeedFactor sets. In a header of its
 * own for the files that need only the range. */
typedef struct MotionRange {
    /* 0x00 */ float startFrame;
    /* 0x04 */ float endFrame;
    /* 0x08 */ float speed;
    /* 0x0C */ float currentFrame;
} MotionRange;
CHECK_SIZEOF(MotionRange, 0x10);

#endif
