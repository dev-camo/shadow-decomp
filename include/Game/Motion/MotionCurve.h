#ifndef GAME_MOTION_MOTIONCURVE_H
#define GAME_MOTION_MOTIONCURVE_H

#include "Game/Motion/MotionRange.h"
#include "layout_check.h"

/* The curves of the motions and the reading of their keys (MotionCurve.cpp). All names here are
 * inferred. */

/* The header of a curve in the data of a motion; its keys follow. A key is a 16-bit header and two
 * or three half-precision floats. The next curve lies size bytes behind this one. */
struct MotionCurve {
    /* 0x00 */ int size;
    /* 0x04 */ unsigned short keyCount;
    /* 0x06 */ signed char trailingBytes; /* unused ones behind the last key */
    /* 0x07 */ signed char hasNext;
};
CHECK_SIZEOF(MotionCurve, 0x8);

/* Bits of MotionKeyCursor.flags. A held bit means that the evaluator of that output found a
 * constant result behind the last key, or before the first one, and keeps it in cachedValue and
 * cachedSlope. */
#define MOTION_CURSOR_VALUE_HELD 0x1
#define MOTION_CURSOR_SLOPE_HELD 0x2
#define MOTION_CURSOR_BOTH_HELD 0x4
#define MOTION_CURSOR_FLAT_SEGMENT 0x8 /* the value between the two keys is cachedValue */

/* A key of a curve. */
struct MotionKey {
    /* 0x00 */ float time;
    /* 0x04 */ float tangentIn;
    /* 0x08 */ float tangentOut;
    /* 0x0C */ float value;
};
CHECK_SIZEOF(MotionKey, 0x10);

/* A place in the keys of a curve, with the two keys around the current frame. */
struct MotionKeyCursor {
    /* 0x00 */ short index; /* of the key at position */
    /* 0x02 */ short keyCount;
    /* 0x04 */ unsigned int flags;
    /* 0x08 */ const unsigned short *position; /* the key that is read next */
    /* 0x0C */ MotionCurve *curve;
    /* 0x10 */ float cachedValue;
    /* 0x14 */ float cachedSlope;
    /* 0x18 */ unsigned char field_0x18[8];
    /* 0x20 */ MotionKey current;
    /* 0x30 */ MotionKey next;
};
CHECK_SIZEOF(MotionKeyCursor, 0x40);

/* How the values between two keys are calculated. The game always has the cubic one. */
enum MotionInterpolation { MOTION_INTERPOLATION_CUBIC, MOTION_INTERPOLATION_LINEAR };

extern "C" {

void MotionPlaybackInit();
/* Returns the kind of interpolation that was set before. */
int MotionSetInterpolation(int interpolation);
/* Sets the frame that the cursors move to, and the speed: below 0 they go backwards. */
void MotionPlaybackSetRange(MotionRange *range);

/* The value between two keys at a frame, its slope, or both. */
float MotionHermiteEvalValue(MotionKey *from, MotionKey *to, float frame);
float MotionHermiteEvalSlope(MotionKey *from, MotionKey *to, float frame);
void MotionHermiteEvalBoth(float *value, float *slope, MotionKey *from, MotionKey *to, float frame);
float MotionLinearEvalValue(MotionKey *from, MotionKey *to, float frame);
float MotionLinearEvalSlope(MotionKey *from, MotionKey *to, float frame);
void MotionLinearEvalBoth(float *value, float *slope, MotionKey *from, MotionKey *to, float frame);

/* The value of the curve at the current frame, its slope, or both. The backward ones step back when
 * the frame lies before the current key, the forward ones step on when it lies behind the next. */
float MotionKeyCursorEvalValueForward(MotionKeyCursor *cursor);
float MotionKeyCursorEvalSlopeForward(MotionKeyCursor *cursor);
void MotionKeyCursorEvalBothForward(float *value, float *slope, MotionKeyCursor *cursor);
float MotionKeyCursorEvalValueBackward(MotionKeyCursor *cursor);
float MotionKeyCursorEvalSlopeBackward(MotionKeyCursor *cursor);
void MotionKeyCursorEvalBothBackward(float *value, float *slope, MotionKeyCursor *cursor);

/* Puts the cursor on a curve, at the keys around the current frame. */
void MotionKeyCursorInit(MotionKeyCursor *cursor, MotionCurve *curve);
void MotionKeyCursorClear(MotionKeyCursor *cursor);
/* Starts again from the first key, or from the last one when the motion runs backwards. */
void MotionKeyCursorRewind(MotionKeyCursor *cursor);
}

#endif
