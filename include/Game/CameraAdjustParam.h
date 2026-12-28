#ifndef GAME_CAMERAADJUSTPARAM_H
#define GAME_CAMERAADJUSTPARAM_H

#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* The parameters of a camera adjuster (name inferred from CameraAdjust), which the constructors at
 * 0x8000B31C, 0x8000B2C0 and 0x8000B264 build. ExternalCameraRequest holds two of them, at 0x10 and
 * 0x40, and copies the blocks fn_801CED24 is given into them; the Coaster gadget passes one to
 * fn_801CEA54. The constructors store the floats at 0x0 and 0x4 (0.0, the one argument twice, or
 * the two arguments), clear the word at 0x8 and clear the 0x10 bytes at 0xC and at 0x1C with one
 * memset each; the destructor (0x8000B228) does nothing. The size is the distance between two such
 * blocks on the stack of Game/PlayerEffect.cpp's camera demo (USA (GUPE8P) 0x800A5C74, at r1+0x30
 * and r1+0x5C). The meanings of the words after the floats are unknown. The split after the floats
 * follows those constructors and the implicit copies in ExternalCameraRequest's constructor
 * (0x801C8B9C) and UnkCameraSources_801C9200::SetExternal (0x801C9018), which copy the floats with
 * floating-point loads and stores, then the word at 0x8 on its own and then each array in pairs of
 * words. The arrays' element type is not known (byte arrays copy the same way). */
class CameraAdjustParam {
  public:
    /* 0x8000B31C: stores 0.0 (the constant at 0x805F1740) in both floats. */
    CameraAdjustParam();
    CameraAdjustParam(float sec);
    CameraAdjustParam(float sec, float aovSec);
    ~CameraAdjustParam();

    /* The seconds that an adjustment of the camera takes, for the points and for the angle of view,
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
