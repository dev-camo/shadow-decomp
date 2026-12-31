#ifndef GAME_CAMERA_CAMERAADJUSTPARAM_H
#define GAME_CAMERA_CAMERAADJUSTPARAM_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The parameters of a camera adjuster (name inferred from CameraAdjust). The members behind the two
 * times have no known reader. That they are a word and two arrays of four follows from the
 * constructors, which clear the word and then each array with a memset of its own, and from the
 * implicit copies in ExternalCameraRequest's constructor (USA (GUPE8P) 0x801C8B9C) and in
 * PJSCamera::StageBaseCamera::SetExternal (0x801C9018), which copy each array in pairs of words.
 * The type of the arrays' elements is not known: byte arrays are copied the same way. */
class CameraAdjustParam {
  public:
    /* No time at all, sec for both times, or a value for each; the other members are cleared. */
    CameraAdjustParam();
    CameraAdjustParam(float sec);
    CameraAdjustParam(float sec, float aovSec);
    ~CameraAdjustParam();

    /* The seconds that an adjustment takes for the eye and the look point and for the view angles,
     * named after the labels SEC and AOV_SEC of the set camera editor in the North American Xbox
     * release (0x169313, 0x1693D4). */
    /* 0x00 */ float m_sec;
    /* 0x04 */ float m_aovSec;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC[4];
    /* 0x1C */ u32 field_0x1C[4];
};
CHECK_SIZEOF(CameraAdjustParam, 0x2C);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
