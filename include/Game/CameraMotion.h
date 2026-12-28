#ifndef GAME_CAMERAMOTION_H
#define GAME_CAMERAMOTION_H

#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkCameraMotion_80012510;

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* The values of a camera motion at one time (placeholder name): fn_8000F9E8 sets a value's bit of
 * the flags when its track's reader returns nonzero. The constructor initialises nothing, so only
 * the flags are always written. The eye and look points are the camera's points, and the two angles
 * are in units of a half turn per 0x8000 (their use in fn_8000FBFC and fn_80010010). */
struct UnkCameraMotionSample_8000F9E8 {
    /* Does nothing; called out of line (0x8001000C). */
    UnkCameraMotionSample_8000F9E8();

    /* 0x00 */ Vector3 m_eye;  /* flags 0x1, 0x2 and 0x4 */
    /* 0x0C */ Vector3 m_look; /* flags 0x8, 0x10 and 0x20 */
    /* 0x18 */ s32 field_0x18; /* flag 0x40 */
    /* 0x1C */ s32 field_0x1C; /* flag 0x80: the view angle */
    /* 0x20 */ u32 m_flags;
};
CHECK_SIZEOF(UnkCameraMotionSample_8000F9E8, 0x24);

extern "C" {
/* A chunk of the camera resources that fn_80010290 passes to fn_8000F8B4 when its type byte is
 * 'C' (placeholder names; the meaning of the words is unknown). */
struct UnkCameraChunkData_8000F8B4 {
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
CHECK_SIZEOF(UnkCameraChunkData_8000F8B4, 0x30);
struct UnkCameraChunk_8000F8B4 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ UnkCameraChunkData_8000F8B4 *field_0x4;
};
CHECK_SIZEOF(UnkCameraChunk_8000F8B4, 0x8);
/* Reverses the byte order of the chunk's first word and, when that word is then 0xFF, of eight
 * words of the record it points to (behaviour from its body). */
void fn_8000F8B4(UnkCameraChunk_8000F8B4 *chunk);
/* Fills sample with the values the motion's tracks give at time (behaviour from its body). The
 * motion must hold valid tracks with supported encodings for the values to be set. */
void fn_8000F9E8(UnkCameraMotionSample_8000F9E8 *sample, const UnkCameraMotion_80012510 *motion,
                 float time);
/* Applies the camera motion at time, transformed by matrix, to the camera mode (behaviour inferred;
 * the by-value pointer and the const qualifiers are inferred). motion must not be null; it is
 * skipped unless the low halfword of its flags is 2, and on that path mode and matrix must be live.
 * Values without a flag keep their defaults before the matrix is applied: eye (0, 0, -1), look
 * point (0, 0, 0). */
void fn_8000FBFC(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                 const UnkCameraMotion_80012510 *motion, const Matrix34 *matrix, float time);
/* Applies the camera motion at time to the mode of camera unit 0 (behaviour from its body). motion
 * must not be null; it is skipped unless the low halfword of its flags is 2. offset, when not null,
 * is added only to the coordinates whose flags are set: the others keep their defaults, eye
 * (0, 0, -1) and look point (0, 0, 0), so a missing z of the eye stays -1 whatever the offset. */
void fn_80010010(const UnkCameraMotion_80012510 *motion, float time, const Vector3 *offset);
}

#endif
