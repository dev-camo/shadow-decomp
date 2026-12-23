/* Camera parameter blocks, USA (GUPE8P) 0x8000B228-0x8000B50C (the same in Japan (GUPJ8P) and
 * PAL (GUPP8P)): the special members of the 0x24-byte part of UnkCameraModeParams_8000EBB0, the
 * record built from that part, its two point getters and UnkCameraParams_8000B31C's constructors
 * and destructor. The original file name is unknown; the unit is named after the parameter class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstring>

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"

UnkCameraModePart_8000B4AC::UnkCameraModePart_8000B4AC()
    : field_0x0(lbl_8056EE28.x), field_0x4(lbl_8056EE28.y), field_0x8(lbl_8056EE28.z),
      field_0xC(lbl_8056EE34.x), field_0x10(lbl_8056EE34.y), field_0x14(lbl_8056EE34.z),
      field_0x18(g_unk805F1708), field_0x1C(g_unk805EDFA8.x), field_0x20(g_unk805EDFA8.y) {}

UnkCameraModePart_8000B4AC::UnkCameraModePart_8000B4AC(const Vector3 &start, const Vector3 &end,
                                                       float value,
                                                       const UnkViewAngles_80171D6C &pair)
    : field_0x0(start.x), field_0x4(start.y), field_0x8(start.z), field_0xC(end.x),
      field_0x10(end.y), field_0x14(end.z), field_0x18(value), field_0x1C(pair.x),
      field_0x20(pair.y) {}

UnkCameraModePart_8000B4AC::~UnkCameraModePart_8000B4AC() {}

UnkCameraModePoints_8000AA70 fn_8000B3B4(const UnkCameraModeParams_8000EBB0 &params) {
    const UnkCameraModePart_8000B4AC &part = params.field_0x0;
    return UnkCameraModePoints_8000AA70(Vector3(part.field_0x0, part.field_0x4, part.field_0x8),
                                        Vector3(part.field_0xC, part.field_0x10, part.field_0x14),
                                        part.field_0x18,
                                        UnkViewAngles_80171D6C(part.field_0x1C, part.field_0x20));
}

Vector3 fn_8000B398(const UnkCameraModeParams_8000EBB0 *params) {
    const UnkCameraModePart_8000B4AC &part = params->field_0x0;
    return Vector3(part.field_0x0, part.field_0x4, part.field_0x8);
}

Vector3 fn_8000B37C(const UnkCameraModeParams_8000EBB0 *params) {
    const UnkCameraModePart_8000B4AC &part = params->field_0x0;
    return Vector3(part.field_0xC, part.field_0x10, part.field_0x14);
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C()
    : field_0x0(0.0f), field_0x4(0.0f), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C(float value)
    : field_0x0(value), field_0x4(value), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::UnkCameraParams_8000B31C(float value0, float value4)
    : field_0x0(value0), field_0x4(value4), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

UnkCameraParams_8000B31C::~UnkCameraParams_8000B31C() {}
