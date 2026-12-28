/* The constructors and the destructor of the camera modes' parameter block, USA (GUPE8P)
 * 0x8000EAE8-0x8000EC28 (the original file name is unknown; the unit is named after the class).
 * They are not part of CameraMode's file: the destructor of CameraMode calls
 * ~UnkCameraModeParams_8000EBB0 (0x8000E984; in the E3 2005 prototype (G9SJ8P) 0x8001DF18), which
 * the game's automatic inlining would have expanded within one file. Whether the code behind
 * them, which belongs to CameraRequest (from 0x8000EC28), was in the same original file is open.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CameraModeParam.h"

#include <cstring>

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0() : m_modeFlag(0), m_uint(0) {
    m_extraEye.x = 0.0f;
    m_extraEye.y = 0.0f;
    m_extraEye.z = 0.0f;
    m_extraLook.x = 0.0f;
    m_extraLook.y = 0.0f;
    m_extraLook.z = 0.0f;
    memset(m_int, 0, sizeof(m_int));
    memset(m_float, 0, sizeof(m_float));
}

UnkCameraModeParams_8000EBB0::UnkCameraModeParams_8000EBB0(const Vector3 &eye, const Vector3 &look,
                                                           float value,
                                                           const UnkViewAngles_80171D6C &pair,
                                                           int modeFlag)
    : field_0x0(eye, look, value, pair), m_modeFlag(modeFlag), m_uint(0) {
    m_extraEye.x = 0.0f;
    m_extraEye.y = 0.0f;
    m_extraEye.z = 0.0f;
    m_extraLook.x = 0.0f;
    m_extraLook.y = 0.0f;
    m_extraLook.z = 0.0f;
    memset(m_int, 0, sizeof(m_int));
    memset(m_float, 0, sizeof(m_float));
}

UnkCameraModeParams_8000EBB0::~UnkCameraModeParams_8000EBB0() {}
