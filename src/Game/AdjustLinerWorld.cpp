/* PJSCamera::AdjustLinerWorld (described in Game/AdjustLinerWorld.h), USA (GUPE8P)
 * 0x801CFB28-0x801CFCCC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustLinerWorld.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"

using PJSCamera::AdjustLinerWorld;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraView;

AdjustLinerWorld::~AdjustLinerWorld() {}

void AdjustLinerWorld::UnkSlot1(const CameraView *, CameraMode *) {}

/* Moves the eye and look points of the record at 0x30 towards the mode's by the fraction
 * m_positionRate, each point independently, and the roll (the z that GetAngles returns for each
 * record) likewise, and stores the results in the record at 0x64. */
void AdjustLinerWorld::UnkSlot2(CameraMode *mode, float) {
    const Vector3 &fromEye = field_0x30.m_eye;
    const Vector3 &fromLook = field_0x30.m_look;
    float toValue = mode->m_view.GetAngles().z;
    float fromValue = field_0x30.GetAngles().z;
    float value = fromValue + (toValue - fromValue) * m_positionRate;
    Vector3 eye(mode->m_view.m_eye - fromEye);
    Vector3 look(mode->m_view.m_look - fromLook);

    eye *= m_positionRate;
    look *= m_positionRate;
    field_0x64.SetPoints(eye + fromEye, look + fromLook, value);
}

CameraAdjust *AdjustLinerWorld::Create(const CameraAdjustParam &params) {
    return new AdjustLinerWorld(params);
}

int AdjustLinerWorld::UnkSlot0() {
    return 1;
}
