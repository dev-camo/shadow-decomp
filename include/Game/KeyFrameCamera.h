#ifndef GAME_KEYFRAMECAMERA_H
#define GAME_KEYFRAMECAMERA_H

#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* The cameras of the key frame files (Game/KeyFrameFile.h) and the use of the camera motions. All
 * names are inferred. */

/* The settings of a camera (KeyFrameCamera::record). What the words mean is unknown: the game only
 * reverses the byte order of those that have a name of their own here. */
struct KeyFrameCameraRecord {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC;
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u32 field_0x14;
    /* 0x18 */ u8 field_0x18[0x20 - 0x18];
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u8 field_0x24[0x2C - 0x24];
    /* 0x2C */ u32 field_0x2C;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(KeyFrameCameraRecord, 0x30);

/* A camera, the record of a chunk "NSC?". No file on the discs of the GameCube releases has one. */
struct KeyFrameCamera {
    /* Only cameras of type 0xFF have a record that the game converts. */
    /* 0x0 */ s32 type;
    /* 0x4 */ KeyFrameCameraRecord *record;
};
CHECK_SIZEOF(KeyFrameCamera, 0x8);

/* The values of a camera motion at a frame. */
struct CameraMotionSample {
    /* What a track of a camera motion drives: the bits of KeyFrameTrack::type above the low byte.
     * All motions on the discs of the GameCube releases have the six tracks of the eye and the look
     * point, 59 of the 222 the roll, and none has the view angle. */
    enum Track {
        TRACK_EYE_X = 0x100,
        TRACK_EYE_Y = 0x200,
        TRACK_EYE_Z = 0x400,
        TRACK_LOOK_X = 0x40000,
        TRACK_LOOK_Y = 0x80000,
        TRACK_LOOK_Z = 0x100000,
        TRACK_ROLL = 0x200000,
        TRACK_VIEW_ANGLE = 0x10000000
    };
    /* The values that a track has given. */
    enum Flag {
        FLAG_EYE_X = 0x1,
        FLAG_EYE_Y = 0x2,
        FLAG_EYE_Z = 0x4,
        FLAG_LOOK_X = 0x8,
        FLAG_LOOK_Y = 0x10,
        FLAG_LOOK_Z = 0x20,
        FLAG_ROLL = 0x40,
        FLAG_VIEW_ANGLE = 0x80
    };

    /* Sets nothing: a value without its flag is not valid. Called out of line (USA (GUPE8P)
     * 0x8001000C). */
    CameraMotionSample();

    /* 0x00 */ Vector3 m_eye;
    /* 0x0C */ Vector3 m_look;
    /* The two angles are in units of half a turn per 0x8000. */
    /* 0x18 */ s32 m_roll;
    /* 0x1C */ s32 m_viewAngle;
    /* 0x20 */ u32 m_flags;
};
CHECK_SIZEOF(CameraMotionSample, 0x24);

/* Reverses the byte order of a camera's words. Its pointer must have been converted before. */
void SwapKeyFrameCamera(KeyFrameCamera *camera);
/* Reads the tracks of a camera motion at frame. */
void SampleCameraMotion(CameraMotionSample *sample, const KeyFrameMotion *motion, float frame);
/* Gives a camera mode the place that a camera motion has at frame, transformed by matrix, its
 * rotation and, when the motion has one, its view angle. Does nothing for a motion of another type.
 * An eye coordinate without a track is that of (0, 0, -1), one of the look point 0, both before the
 * matrix is applied. The North American Xbox release passes mode by reference and frame before
 * matrix (0x23950). The const parameters are inferred. */
void ApplyCameraMotionToMode(
    const boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> &mode,
    const KeyFrameMotion *motion, float frame, const Matrix34 *matrix);
/* The same for the view of camera unit 0, whose points are moved by offset, which can be null. A
 * coordinate without a track is not moved: the z of the eye stays -1 then. */
void ApplyCameraMotion(const KeyFrameMotion *motion, float frame, const Vector3 *offset);

#endif
