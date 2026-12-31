/* The parameters of the camera adjusters (CameraAdjustParam.h) and the view in the parameters
 * of the camera modes (CameraViewParam in CameraModeParam.h), USA (GUPE8P)
 * 0x8000B228-0x8000B50C (the same in Japan (GUPJ8P) and PAL (GUPP8P)). File name inferred from
 * CameraAdjustParam: the North American Xbox release links the files of a folder in alphabetical
 * order, and this one (0x283A0) stands between CameraAdjust.cpp and CameraFactory.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstring>

#include "Game/Camera/CameraAdjustParam.h"
#include "Game/Camera/CameraModeParam.h"
#include "Game/Camera/CameraView.h"

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::CameraViewParam;
using SonicteamUSA::System::Camera::g_defaultEye;
using SonicteamUSA::System::Camera::g_defaultLook;
using SonicteamUSA::System::Camera::g_defaultRoll;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::ViewAngles;

CameraViewParam::CameraViewParam()
    : m_eyeX(g_defaultEye.x), m_eyeY(g_defaultEye.y), m_eyeZ(g_defaultEye.z),
      m_lookX(g_defaultLook.x), m_lookY(g_defaultLook.y), m_lookZ(g_defaultLook.z),
      m_roll(g_defaultRoll), m_viewAngleX(g_defaultViewAngles.x),
      m_viewAngleY(g_defaultViewAngles.y) {}

CameraViewParam::CameraViewParam(const Vector3 &eye, const Vector3 &look, float roll,
                                 const ViewAngles &viewAngles)
    : m_eyeX(eye.x), m_eyeY(eye.y), m_eyeZ(eye.z), m_lookX(look.x), m_lookY(look.y),
      m_lookZ(look.z), m_roll(roll), m_viewAngleX(viewAngles.x), m_viewAngleY(viewAngles.y) {}

CameraViewParam::~CameraViewParam() {}

CameraView CameraViewParam::GetView() const {
    return CameraView(Vector3(m_eyeX, m_eyeY, m_eyeZ), Vector3(m_lookX, m_lookY, m_lookZ), m_roll,
                      ViewAngles(m_viewAngleX, m_viewAngleY));
}

Vector3 CameraViewParam::GetEye() const {
    return Vector3(m_eyeX, m_eyeY, m_eyeZ);
}

Vector3 CameraViewParam::GetLook() const {
    return Vector3(m_lookX, m_lookY, m_lookZ);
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
