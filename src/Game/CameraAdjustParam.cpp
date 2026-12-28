/* The parameters of the camera adjusters (Game/CameraAdjustParam.h) and the view in the parameters
 * of the camera modes (CameraViewParam in Game/CameraModeParam.h), USA (GUPE8P)
 * 0x8000B228-0x8000B50C (the same in Japan (GUPJ8P) and PAL (GUPP8P)). File name inferred from
 * CameraAdjustParam: the North American Xbox release links the files of a folder in alphabetical
 * order, and this one (0x283A0) stands between CameraAdjust.cpp and CameraFactory.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstring>

#include "Game/CameraAdjustParam.h"
#include "Game/CameraModeParam.h"
#include "Game/CameraView.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::CameraViewParam;
using SonicteamUSA::System::Camera::ViewAngles;

CameraViewParam::CameraViewParam()
    : m_eyeX(lbl_8056EE28.x), m_eyeY(lbl_8056EE28.y), m_eyeZ(lbl_8056EE28.z),
      m_lookX(lbl_8056EE34.x), m_lookY(lbl_8056EE34.y), m_lookZ(lbl_8056EE34.z),
      field_0x18(g_unk805F1708), field_0x1C(g_unk805EDFA8.x), field_0x20(g_unk805EDFA8.y) {}

CameraViewParam::CameraViewParam(const Vector3 &eye, const Vector3 &look, float value,
                                 const ViewAngles &pair)
    : m_eyeX(eye.x), m_eyeY(eye.y), m_eyeZ(eye.z), m_lookX(look.x), m_lookY(look.y),
      m_lookZ(look.z), field_0x18(value), field_0x1C(pair.x), field_0x20(pair.y) {}

CameraViewParam::~CameraViewParam() {}

CameraView fn_8000B3B4(const CameraModeParam &params) {
    const CameraViewParam &part = params.field_0x0;
    return CameraView(Vector3(part.m_eyeX, part.m_eyeY, part.m_eyeZ),
                      Vector3(part.m_lookX, part.m_lookY, part.m_lookZ), part.field_0x18,
                      ViewAngles(part.field_0x1C, part.field_0x20));
}

Vector3 fn_8000B398(const CameraModeParam *params) {
    const CameraViewParam &part = params->field_0x0;
    return Vector3(part.m_eyeX, part.m_eyeY, part.m_eyeZ);
}

Vector3 fn_8000B37C(const CameraModeParam *params) {
    const CameraViewParam &part = params->field_0x0;
    return Vector3(part.m_lookX, part.m_lookY, part.m_lookZ);
}

CameraAdjustParam::CameraAdjustParam() : m_sec(0.0f), m_aovSec(0.0f), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

CameraAdjustParam::CameraAdjustParam(float sec) : m_sec(sec), m_aovSec(sec), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

CameraAdjustParam::CameraAdjustParam(float sec, float aovSec)
    : m_sec(sec), m_aovSec(aovSec), field_0x8(0) {
    memset(field_0xC, 0, sizeof(field_0xC));
    memset(field_0x1C, 0, sizeof(field_0x1C));
}

CameraAdjustParam::~CameraAdjustParam() {}
