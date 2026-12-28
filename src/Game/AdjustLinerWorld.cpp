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

/* Moves the start and end points of the record at 0x30 towards the mode's by the fraction
 * m_positionRate, each point independently, and the roll (the z that GetAngles returns for each
 * record) likewise, and stores the results in the record at 0x64. */
void AdjustLinerWorld::UnkSlot2(CameraMode *mode, float) {
    const Vector3 &fromStart = field_0x30.m_start;
    const Vector3 &fromEnd = field_0x30.m_end;
    float toValue = mode->m_points.GetAngles().z;
    float fromValue = field_0x30.GetAngles().z;
    float value = fromValue + (toValue - fromValue) * m_positionRate;
    Vector3 start(mode->m_points.m_start - fromStart);
    Vector3 end(mode->m_points.m_end - fromEnd);

    start *= m_positionRate;
    end *= m_positionRate;
    field_0x64.SetPoints(start + fromStart, end + fromEnd, value);
}

CameraAdjust *AdjustLinerWorld::Create(const CameraAdjustParam &params) {
    return new AdjustLinerWorld(params);
}

int AdjustLinerWorld::UnkSlot0() {
    return 1;
}
