/* PJSCamera::AdjustLinerWorld (described in Game/AdjustLinerWorld.h), USA (GUPE8P)
 * 0x801CFB28-0x801CFCCC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustLinerWorld.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8040_vector_types.h"

using PJSCamera::AdjustLinerWorld;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

AdjustLinerWorld::~AdjustLinerWorld() {}

void AdjustLinerWorld::UnkSlot1(const UnkCameraModePoints_8000AA70 *, CameraMode *) {}

/* Moves the start and end points of the record at 0x30 towards the mode's by the fraction
 * field_0x9C, each point independently, and the float after them (the z that fn_8000A610 returns
 * for each record) likewise, and stores the results in the record at 0x64. */
void AdjustLinerWorld::UnkSlot2(CameraMode *mode, float) {
    const Fn8040Vector3 &fromStart = field_0x30.m_start;
    const Fn8040Vector3 &fromEnd = field_0x30.m_end;
    float toValue = fn_8000A610(&mode->m_points.m_start).z;
    float fromValue = fn_8000A610(&field_0x30.m_start).z;
    float value = fromValue + (toValue - fromValue) * field_0x9C;
    Fn8040Vector3 start(mode->m_points.m_start - fromStart);
    Fn8040Vector3 end(mode->m_points.m_end - fromEnd);

    fn_8040CE38(&start, field_0x9C);
    fn_8040CE38(&end, field_0x9C);
    fn_8000A588(&field_0x64, start + fromStart, end + fromEnd, value);
}

CameraAdjust *AdjustLinerWorld::Create(const UnkCameraParams_8000B31C &params) {
    return new AdjustLinerWorld(params);
}

int AdjustLinerWorld::UnkSlot0() {
    return 1;
}
