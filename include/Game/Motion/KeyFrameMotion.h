#ifndef GAME_MOTION_KEYFRAMEMOTION_H
#define GAME_MOTION_KEYFRAMEMOTION_H

#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameFile;

/* The motions of cameras and lights in the key frame files (KeyFrameFile.h): a motion has a
 * track for each value that it changes, and a track has the value at its key frames. In the NN
 * library they are NNS_MOTION and NNS_SUBMOTION. The numbers of motions and tracks below are those
 * of the 222 .SNB files on a disc of the GameCube releases, which are the same in the three
 * regions. */

/* What a motion does at its ends and a track outside its range: bits 16 to 23 of
 * KeyFrameMotion::type and KeyFrameTrack::interpolation. All motions have None, all tracks have
 * Clamp. */
namespace KeyFrameRepeat {
enum Id {
    None = 0x10000,
    Clamp = 0x20000,
    Loop = 0x40000,
    /* Turns round at the end. Only AdvanceMotionFrame knows it. */
    PingPong = 0x80000,
    Mask = 0xFF0000
};
} // namespace KeyFrameRepeat

/* A track: one value of a motion at its key frames. */
struct KeyFrameTrack {
    /* The bits of type are constants of type unsigned long, not enumerators: the PS2 release
     * (SLUS-21261) tests type as a 64-bit number, which that type is there (lwu at 0x3CB7C8 and
     * 0x4019D0, and the mask at 0x401768). */

    /* The low byte of type: how the keys hold their frames, one of two bits, and their values when
     * these are angles; without such a bit the values are floats. The game tests the whole byte
     * when it reverses the keys' byte order, and KEY_ANGLE16 when it reads an angle. */
    /* The frame is a float (1,332 tracks, all with float values). */
    static const unsigned long KEY_FRAME_FLOAT = 0x1;
    /* The frame is a 16-bit integer. */
    static const unsigned long KEY_FRAME16 = 0x2;
    /* The value is a 32-bit angle (no track). SwapKeyFrameMotion expects this bit alone, although
     * the frame needs one as well. */
    static const unsigned long KEY_ANGLE32 = 0x8;
    /* The value is a 16-bit angle (59 tracks, all of them with KEY_FRAME16). */
    static const unsigned long KEY_ANGLE16 = 0x10;
    static const unsigned long KEY_MASK = 0xFF;
    /* The rest of type: what the track drives, a CameraMotionSample::Track or a
     * LightMotionSample::Track. */
    static const unsigned long TARGET_MASK = 0xFFFFFF00;

    /* The low half of interpolation: how the values between two keys are found. */
    enum Interpolation {
        INTERPOLATION_LINEAR = 0x2,
        /* 73 tracks, each with a single key. The game reads them as linear ones, except those with
         * KEY_ANGLE32, for which it finds no value. */
        INTERPOLATION_CONSTANT = 0x4,
        INTERPOLATION_HERMITE = 0x20,
        INTERPOLATION_MASK = 0xFFFF
    };

    /* KEY_ bits and, above them, what the track drives. */
    /* 0x00 */ u32 type;
    /* An Interpolation and a KeyFrameRepeat. */
    /* 0x04 */ u32 interpolation;
    /* What the track belongs to when a motion has several nodes or materials: 0 in every file. The
     * game does not read this word and the next two. */
    /* 0x08 */ s32 id;
    /* The range of the motion. */
    /* 0x0C */ float motionStartFrame;
    /* 0x10 */ float motionEndFrame;
    /* The frames of the first and the last key. */
    /* 0x14 */ float startFrame;
    /* 0x18 */ float endFrame;
    /* 0x1C */ s32 keyCount;
    /* The size of a key in bytes, which the game does not read. */
    /* 0x20 */ u32 keySize;
    /* Their type depends on the KEY_ bits and on Interpolation (KeyFrameMotion.cpp). */
    /* 0x24 */ void *keys;
};
CHECK_SIZEOF(KeyFrameTrack, 0x28);

/* A motion. */
struct KeyFrameMotion {
    /* What the motion moves: the low half of type. */
    enum Type { TYPE_CAMERA = 2, TYPE_LIGHT = 4, TYPE_MASK = 0xFFFF };

    /* A Type and a KeyFrameRepeat. Every file also has the bit 0x10000000, the mark of the format's
     * second version, which the game does not read. */
    /* 0x00 */ u32 type;
    /* 0x04 */ float startFrame;
    /* 0x08 */ float endFrame;
    /* 0x0C */ s32 trackCount;
    /* 0x10 */ KeyFrameTrack *tracks;
    /* The frames per second: 30 in 176 files, 60 in 43 and 24 in 3. The game neither reads nor
     * converts it, so it keeps the byte order of the file. */
    /* 0x14 */ float frameRate;
    /* 0 in every file. */
    /* 0x18 */ u32 reserved[2];
};
CHECK_SIZEOF(KeyFrameMotion, 0x20);

/* Returns the camera motion (type TYPE_CAMERA, chunk "NSMC") or the light motion (TYPE_LIGHT,
 * "NSML") of a converted file, or null when it has none or for another type. */
KeyFrameMotion *GetKeyFrameMotion(KeyFrameFile *file, int type);
/* Moves frame on by speed, or back when speed is negative. When the frame then reaches or passes
 * the motion's end, or its start on the way back, the function applies the motion's KeyFrameRepeat
 * and returns 1, otherwise 0. The result can lie outside the range: with None the frame goes on,
 * and PingPong reverses speed and reflects the frame only once (from 0 to 10 with speed 12, frame 1
 * becomes 7, but frame 9 becomes -1). Loop needs an end above the start, and a length large enough
 * to change the frame, or it does not terminate. */
int AdvanceMotionFrame(const KeyFrameMotion *motion, float *frame, float *speed);
/* Store the value of a track at frame: a float, or an angle in units of half a turn per 0x8000.
 * They return 1, or 0 when there is no value: when frame is outside the range of the track once its
 * KeyFrameRepeat has been applied, and in SampleAngleTrack for the constant keys of KEY_ANGLE32.
 * For an unknown interpolation they return 1 but store nothing. The track needs at least one
 * key. */
int SampleFloatTrack(float *value, const KeyFrameTrack *track, float frame);
int SampleAngleTrack(s32 *angle, const KeyFrameTrack *track, float frame);
/* Reverses the byte order of a motion, its tracks and their keys. The pointers must have been
 * converted before. */
void SwapKeyFrameMotion(KeyFrameMotion *motion);

#endif
