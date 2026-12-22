/* PJSCamera::AdjustCosRot (described in Game/AdjustCosRot.h), USA (GUPE8P) 0x80358BC8-0x803591B4.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/AdjustCosRot.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/PlayerManage.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::AdjustCosRot;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

UnkEntryPart_801CFA4C::UnkEntryPart_801CFA4C()
    : field_0x34(lbl_805E07A0), field_0x40(lbl_805E07A0) {}

UnkEntryPart_801CFA4C::~UnkEntryPart_801CFA4C() {}

/* Interpolates from from to to by t: the parts along axis linearly, the parts across it by
 * rotating from's towards to's and interpolating the length. When either perpendicular part is
 * shorter than 0.01, the result's perpendicular part is to's. When the two perpendicular parts
 * are parallel, the rotation axis is axis. axis must be of unit length (name inferred). */
static Fn8040Vector3 RotateLerp(const Fn8040Vector3 &from, const Fn8040Vector3 &to, float t,
                                const Fn8040Vector3 &axis) {
    Fn8040Vector3 fromParallel;
    Fn8040Vector3 fromPerpendicular;
    Fn8040Vector3 toParallel;
    Fn8040Vector3 toPerpendicular;
    Fn8040Vector3 parallel;
    Fn8040Vector3 perpendicular;

    fn_8040F990(&fromParallel, &fromPerpendicular, from, axis);
    fn_8040F990(&toParallel, &toPerpendicular, to, axis);
    parallel = fn_8040F268(&fromParallel, &toParallel, t);

    float fromLength = fn_8040CF50(fromPerpendicular);
    float length = fromLength + (fn_8040CF50(toPerpendicular) - fromLength) * t;
    if (!IsNearZero(fromPerpendicular) && !IsNearZero(toPerpendicular)) {
        fn_8040CE74(&fromPerpendicular);
        fn_8040CE74(&toPerpendicular);
        Fn8040Vector3 rotationAxis(fn_8040CFB8(fromPerpendicular, toPerpendicular));
        if (IsNearZero(rotationAxis)) {
            rotationAxis = axis;
        }
        fn_8040CE74(&rotationAxis);
        float angle = fn_8040F8FC(&fromPerpendicular, &toPerpendicular);
        perpendicular = fn_8040B67C(fn_8040FD8C(rotationAxis, angle * t), fromPerpendicular);
        fn_8040CE38(&perpendicular, length);
    } else {
        perpendicular = toPerpendicular;
    }
    return fn_8040CDD0(&perpendicular, &parallel);
}

AdjustCosRot::AdjustCosRot(const UnkCameraParams_8000B31C &params) : CameraAdjust(params) {}

AdjustCosRot::~AdjustCosRot() {}

void AdjustCosRot::UnkSlot1(const UnkCameraModePoints_8000AA70 *, CameraMode *mode) {
    UnkEntryPart_801CFA4C *part = fn_801CFA4C(UnkManager_80009548::Instance(), mode->field_0xA0);

    field_0xB0 = field_0x30.m_start - part->field_0x40;
    field_0xBC = field_0x30.m_end - field_0x30.m_start;
    field_0xC8 = fn_8040CF50(field_0xBC);
    fn_8040CE74(&field_0xBC);
}

/* With t the fraction field_0x9C. When the character info that fn_800A8C54 returns for the mode's
 * word at 0xA0 still exists, and with p the vector at 0x0 of the object that fn_801C0B98 returns
 * for that word: the offset of the start point from p and the direction to the end point are each
 * interpolated with RotateLerp about the up direction of the record at 0x64, from field_0xB0 and
 * field_0xBC to the mode's, and the direction is scaled to field_0xC8 interpolated to the mode's
 * distance. Otherwise the mode's points are used unchanged and fn_801C0B98 is not called. In both
 * cases the float after the points is interpolated by t from the record at 0x30 to the mode, and
 * the results go into the record at 0x64. The first path requires the manager to have a live
 * entry for the mode's word at 0xA0 with a non-null target at 0xF4, as in AdjustLinerLocal. */
void AdjustCosRot::UnkSlot2(CameraMode *mode, float) {
    Fn8040Vector3 start;
    Fn8040Vector3 direction;
    const Fn8040Vector3 &modeStart = mode->m_points.m_start;
    float value =
        field_0x30.field_0x18 + (mode->m_points.field_0x18 - field_0x30.field_0x18) * field_0x9C;
    boost::shared_ptr<CharInfo> character =
        fn_800A8C54(UnkManager_80074194::Instance(), mode->field_0xA0).lock();

    if (character) {
        /* Matching workaround: declare up as a pointer above target and assign it after offset so
         * the allocator assigns r31 to up and r30 to target while keeping addi after fn_801C0B98.
         * Tried binding const Fn8040Vector3 &up = field_0x64.field_0x24 before target (or at the
         * top of UnkSlot2), which fixes r30/r31 but moves addi before fn_801C0B98 (2 words);
         * binding up between target and offset keeps r30/r31 swapped (8 words); passing
         * field_0x64.field_0x24 directly to both RotateLerp calls drops one instruction (27 words).
         * Revisit if the original declaration order or helper form is recovered. */
        const Fn8040Vector3 *up;
        PJSCamera::PJSCameraTargetInfo *target =
            fn_801C0B98(UnkManager_80009548::Instance(), mode->field_0xA0);
        Fn8040Vector3 offset(modeStart - target->field_0x0);
        up = &field_0x64.field_0x24;

        start = RotateLerp(field_0xB0, offset, field_0x9C, *up) + target->field_0x0;
        Fn8040Vector3 span(mode->m_points.m_end - modeStart);
        float spanLength = fn_8040CF50(span);
        float length = field_0xC8 + (spanLength - field_0xC8) * field_0x9C;
        fn_8040CE74(&span);
        direction = RotateLerp(field_0xBC, span, field_0x9C, *up);
        fn_8040CE74(&direction);
        fn_8040CE38(&direction, length);
        fn_8000A588(&field_0x64, start, start + direction, value);
    } else {
        fn_8000A588(&field_0x64, modeStart, mode->m_points.m_end, value);
    }
}

/* fn_8000ADD0 passes the accumulated field_0x98 as arg0 and the first float of m_params as arg1,
 * and calls this only while field_0xA4 is 1. fn_8000AF74 sets field_0xA4 to 2 when that float is
 * less than or equal to 0.0f, so arg1 is positive here and the division is not by zero. */
float AdjustCosRot::UnkSlot3(float arg0, float arg1) {
    float wave = std::cos(lbl_805FAD38 * (arg0 / arg1));
    return 1.0f - 0.5f * (1.0f + wave);
}

CameraAdjust *AdjustCosRot::Create(const UnkCameraParams_8000B31C &params) {
    return new AdjustCosRot(params);
}

int AdjustCosRot::UnkSlot0() {
    return 4;
}
