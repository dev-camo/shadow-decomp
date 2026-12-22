/* PJSCamera::AdjustLinerLocal (described in Game/AdjustLinerLocal.h), USA (GUPE8P)
 * 0x801CF750-0x801CFB28. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustLinerLocal.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/PlayerManage.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::AdjustLinerLocal;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

AdjustLinerLocal::AdjustLinerLocal(const UnkCameraParams_8000B31C &params) : CameraAdjust(params) {}

AdjustLinerLocal::~AdjustLinerLocal() {}

UnkEntryPart_801CFA4C *fn_801CFA4C(UnkManager_80009548 *manager, int index) {
    return &fn_8000D0F0(manager, index)->field_0xF8;
}

void AdjustLinerLocal::UnkSlot1(const UnkCameraModePoints_8000AA70 *, CameraMode *mode) {
    UnkEntryPart_801CFA4C *part = fn_801CFA4C(UnkManager_80009548::Instance(), mode->field_0xA0);

    field_0xB0 = field_0x30.m_start - part->field_0x40;
    field_0xBC = field_0x30.m_end - field_0x30.m_start;
    field_0xC8 = fn_8040CF50(field_0xBC);
    fn_8040CE74(&field_0xBC);
}

/* With t the fraction field_0x9C. When the character info that fn_800A8C54 returns for the mode's
 * word at 0xA0 still exists, and with p the vector at 0x0 of the object that fn_801C0B98 returns
 * for that word: the new start point is field_0xB0 * (1 - t) + (mode start - p) * t + p, and the
 * new end point is the start point plus field_0xBC * (1 - t) + normalised(mode end - mode start)
 * * t, normalised again and scaled to field_0xC8 * (1 - t) + |mode end - mode start| * t
 * (fn_8040CE74 gives the zero vector for a vector shorter than 1e-6). Otherwise the mode's start
 * and end points are used unchanged, and fn_801C0B98 is not called. In both cases the float after
 * the points is interpolated by t from the record at 0x30 to the mode, and the results go into the
 * record at 0x64. The first path requires the manager to have a live entry for the mode's word at
 * 0xA0 with a non-null target at 0xF4: fn_801C0B98 reads that stored target without a check and
 * this function uses the returned pointer without a null check. */
void AdjustLinerLocal::UnkSlot2(CameraMode *mode, float) {
    Fn8040Vector3 start;
    Fn8040Vector3 direction;
    const Fn8040Vector3 &modeStart = mode->m_points.m_start;
    const Fn8040Vector3 &modeEnd = mode->m_points.m_end;
    float value =
        field_0x30.field_0x18 + (mode->m_points.field_0x18 - field_0x30.field_0x18) * field_0x9C;
    boost::shared_ptr<CharInfo> character =
        fn_800A8C54(UnkManager_80074194::Instance(), mode->field_0xA0).lock();

    if (character) {
        PJSCamera::PJSCameraTargetInfo *target =
            fn_801C0B98(UnkManager_80009548::Instance(), mode->field_0xA0);
        Fn8040Vector3 offset(modeStart - target->field_0x0);

        start = field_0xB0 * (1.0f - field_0x9C) + offset * field_0x9C + target->field_0x0;
        Fn8040Vector3 span(modeEnd - modeStart);
        float spanLength = fn_8040CF50(span);
        float length = field_0xC8 * (1.0f - field_0x9C) + spanLength * field_0x9C;
        fn_8040CE74(&span);
        direction = field_0xBC * (1.0f - field_0x9C) + span * field_0x9C;
        fn_8040CE74(&direction);
        fn_8040CE38(&direction, length);
        fn_8000A588(&field_0x64, start, start + direction, value);
        return;
    }
    fn_8000A588(&field_0x64, modeStart, modeEnd, value);
}

CameraAdjust *AdjustLinerLocal::Create(const UnkCameraParams_8000B31C &params) {
    return new AdjustLinerLocal(params);
}

int AdjustLinerLocal::UnkSlot0() {
    return 2;
}
