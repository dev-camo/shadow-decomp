/* Camera parameter blocks, USA (GUPE8P) 0x8000B228-0x8000B50C (the same in Japan (GUPJ8P) and
 * PAL (GUPP8P)): the special members of the 0x24-byte part of UnkCameraModeParams_8000EBB0, the
 * record built from that part, its two point getters and UnkCameraParams_8000B31C's constructors
 * and destructor. The original file name is unknown; the unit is named after the parameter class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstring>

#include "Game/CameraAdjustParam.h"
#include "Game/CameraModeParam.h"
#include "Game/CameraView.h"

UnkCameraModePart_8000B4AC::UnkCameraModePart_8000B4AC()
    : m_eyeX(lbl_8056EE28.x), m_eyeY(lbl_8056EE28.y), m_eyeZ(lbl_8056EE28.z),
      m_lookX(lbl_8056EE34.x), m_lookY(lbl_8056EE34.y), m_lookZ(lbl_8056EE34.z),
      field_0x18(g_unk805F1708), field_0x1C(g_unk805EDFA8.x), field_0x20(g_unk805EDFA8.y) {}

UnkCameraModePart_8000B4AC::UnkCameraModePart_8000B4AC(const Vector3 &eye, const Vector3 &look,
                                                       float value,
                                                       const UnkViewAngles_80171D6C &pair)
    : m_eyeX(eye.x), m_eyeY(eye.y), m_eyeZ(eye.z), m_lookX(look.x), m_lookY(look.y),
      m_lookZ(look.z), field_0x18(value), field_0x1C(pair.x), field_0x20(pair.y) {}

UnkCameraModePart_8000B4AC::~UnkCameraModePart_8000B4AC() {}

UnkCameraModePoints_8000AA70 fn_8000B3B4(const UnkCameraModeParams_8000EBB0 &params) {
    const UnkCameraModePart_8000B4AC &part = params.field_0x0;
    return UnkCameraModePoints_8000AA70(Vector3(part.m_eyeX, part.m_eyeY, part.m_eyeZ),
                                        Vector3(part.m_lookX, part.m_lookY, part.m_lookZ),
                                        part.field_0x18,
                                        UnkViewAngles_80171D6C(part.field_0x1C, part.field_0x20));
}

Vector3 fn_8000B398(const UnkCameraModeParams_8000EBB0 *params) {
    const UnkCameraModePart_8000B4AC &part = params->field_0x0;
    return Vector3(part.m_eyeX, part.m_eyeY, part.m_eyeZ);
}

Vector3 fn_8000B37C(const UnkCameraModeParams_8000EBB0 *params) {
    const UnkCameraModePart_8000B4AC &part = params->field_0x0;
    return Vector3(part.m_lookX, part.m_lookY, part.m_lookZ);
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C() : m_sec(0.0f), m_aovSec(0.0f), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C(float sec)
    : m_sec(sec), m_aovSec(sec), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C(float sec, float aovSec)
    : m_sec(sec), m_aovSec(aovSec), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::~UnkCameraParams_8000B31C() {}
