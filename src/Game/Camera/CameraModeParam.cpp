/* The constructors and the destructor of the camera modes' parameters, USA (GUPE8P)
 * 0x8000EAE8-0x8000EC28. File name inferred from the class. They are not part of CameraMode's file:
 * the destructor of CameraMode calls ~CameraModeParam (0x8000E984; in the E3 2005 prototype
 * (G9SJ8P) 0x8001DF18), which the game's automatic inlining would have expanded within one file.
 * CameraRequest's functions, which follow them here, have a file of their own too: in the North
 * American Xbox release those of CameraScreenManager (from 0x2BE60) stand between the two.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Camera/CameraModeParam.h"

#include <cstring>

using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::ViewAngles;

CameraModeParam::CameraModeParam() : m_modeFlag(0), m_uint(0) {
    m_extraEye.x = 0.0f;
    m_extraEye.y = 0.0f;
    m_extraEye.z = 0.0f;
    m_extraLook.x = 0.0f;
    m_extraLook.y = 0.0f;
    m_extraLook.z = 0.0f;
    memset(m_int, 0, sizeof(m_int));
    memset(m_float, 0, sizeof(m_float));
}

CameraModeParam::CameraModeParam(const Vector3 &eye, const Vector3 &look, float roll,
                                 const ViewAngles &viewAngles, int modeFlag)
    : m_viewParam(eye, look, roll, viewAngles), m_modeFlag(modeFlag), m_uint(0) {
    m_extraEye.x = 0.0f;
    m_extraEye.y = 0.0f;
    m_extraEye.z = 0.0f;
    m_extraLook.x = 0.0f;
    m_extraLook.y = 0.0f;
    m_extraLook.z = 0.0f;
    memset(m_int, 0, sizeof(m_int));
    memset(m_float, 0, sizeof(m_float));
}

CameraModeParam::~CameraModeParam() {}
