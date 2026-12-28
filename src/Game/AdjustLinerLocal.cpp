/* PJSCamera::AdjustLinerLocal (described in Game/AdjustLinerLocal.h), USA (GUPE8P)
 * 0x801CF750-0x801CFB28. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustLinerLocal.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::AdjustLinerLocal;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraSnapshot;
using SonicteamUSA::System::Camera::CameraView;

AdjustLinerLocal::AdjustLinerLocal(const CameraAdjustParam &params) : CameraAdjust(params) {}

AdjustLinerLocal::~AdjustLinerLocal() {}

void AdjustLinerLocal::UnkSlot1(const CameraView *, CameraMode *mode) {
    const CameraSnapshot &part = CameraManager::Instance()->GetField0xF8(mode->field_0xA0);

    field_0xB0 = field_0x30.m_start - part.field_0x40;
    field_0xBC = field_0x30.m_end - field_0x30.m_start;
    field_0xC8 = field_0xBC.Length();
    field_0xBC.Normalize();
}

/* With t the fraction m_positionRate. When the character info that PlayerManager::GetPlayerByUser
 * returns for the mode's word at 0xA0 still exists, and with p the vector at 0x0 of the target
 * information of the camera unit with that index: the new start point is field_0xB0 * (1 - t) +
 * (mode start - p) * t + p, and the new end point is the start point plus field_0xBC * (1 - t) +
 * normalised(mode end - mode start) * t, normalised again and scaled to field_0xC8 * (1 - t) +
 * |mode end - mode start| * t (Vector3::Normalize gives the zero vector for a vector shorter than
 * 1e-6). Otherwise the mode's start and end points are used unchanged, and the target information
 * is not read. In both cases the roll is interpolated by t from the record at 0x30 to the mode, and
 * the results go into the record at 0x64. The first path requires the unit and its target
 * information to exist: neither is checked. */
void AdjustLinerLocal::UnkSlot2(CameraMode *mode, float) {
    Vector3 start;
    Vector3 direction;
    const Vector3 &modeStart = mode->m_points.m_start;
    const Vector3 &modeEnd = mode->m_points.m_end;
    float value = field_0x30.m_roll + (mode->m_points.m_roll - field_0x30.m_roll) * m_positionRate;
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(mode->field_0xA0).lock();

    if (character) {
        const SonicteamUSA::System::Camera::CameraTargetInfo *target =
            CameraManager::Instance()->GetTargetInfo(mode->field_0xA0);
        Vector3 offset(modeStart - target->m_cameraTargetPos);

        start = field_0xB0 * (1.0f - m_positionRate) + offset * m_positionRate +
                target->m_cameraTargetPos;
        Vector3 span(modeEnd - modeStart);
        float spanLength = span.Length();
        float length = field_0xC8 * (1.0f - m_positionRate) + spanLength * m_positionRate;
        span.Normalize();
        direction = field_0xBC * (1.0f - m_positionRate) + span * m_positionRate;
        direction.Normalize();
        direction *= length;
        field_0x64.SetPoints(start, start + direction, value);
        return;
    }
    field_0x64.SetPoints(modeStart, modeEnd, value);
}

CameraAdjust *AdjustLinerLocal::Create(const CameraAdjustParam &params) {
    return new AdjustLinerLocal(params);
}

int AdjustLinerLocal::UnkSlot0() {
    return 2;
}
