/* PJSCamera::AdjustCosRot (described in Game/AdjustCosRot.h), USA (GUPE8P)
 * 0x80358BC8-0x80359118. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/AdjustCosRot.h"
#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/PlayerManage.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using PJSCamera::AdjustCosRot;
using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

/* Turns from towards to about axis by the fraction t (behaviour from its body; the name is a
 * placeholder). Each vector is split into its part along axis and the remainder. The parts along
 * axis are interpolated with fn_8040F268. The remainders are turned into each other: their
 * lengths are interpolated linearly, and the direction is that of from's remainder turned by t
 * times the angle between the two remainders about their cross product (about axis when the cross
 * product is shorter than 0.01). When either remainder is shorter than 0.01, to's remainder is
 * used unchanged. axis is assumed to be of unit length. */
static Fn8040Vector3 fn_80358F40(const Fn8040Vector3 &from, const Fn8040Vector3 &to, float t,
                                 const Fn8040Vector3 &axis) {
    Fn8040Vector3 fromAlong;
    Fn8040Vector3 fromAcross;
    fn_8040F990(&fromAlong, &fromAcross, from, axis);
    Fn8040Vector3 toAlong;
    Fn8040Vector3 toAcross;
    fn_8040F990(&toAlong, &toAcross, to, axis);

    Fn8040Vector3 along;
    along = fn_8040F268(&fromAlong, &toAlong, t);
    float fromLength = fn_8040CF50(fromAcross);
    float length = fromLength + (fn_8040CF50(toAcross) - fromLength) * t;

    Fn8040Vector3 across;
    if (!(fromAcross.x * fromAcross.x + fromAcross.y * fromAcross.y + fromAcross.z * fromAcross.z <
          0.0001f) &&
        !(toAcross.x * toAcross.x + toAcross.y * toAcross.y + toAcross.z * toAcross.z < 0.0001f)) {
        fn_8040CE74(&fromAcross);
        fn_8040CE74(&toAcross);
        Fn8040Vector3 normal(fn_8040CFB8(fromAcross, toAcross));
        if (normal.x * normal.x + normal.y * normal.y + normal.z * normal.z < 0.0001f) {
            normal = axis;
        }
        fn_8040CE74(&normal);
        float angle = fn_8040F8FC(&fromAcross, &toAcross);
        across = fn_8040FD8C(normal, angle * t) * fromAcross;
        fn_8040CE38(&across, length);
    } else {
        across = toAcross;
    }
    return across + along;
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

/* As AdjustLinerLocal's UnkSlot2, but the offset of the start point and the direction are turned
 * with fn_80358F40 about the record's up vector at 0x24 instead of interpolated linearly.
 * Not matching: two saved registers are swapped (6 of 116 words differ; same length and stack
 * layout). The original keeps the target in r30 and the up vector's address in r31; this build
 * gives the up vector r30. Passing the member directly, declaring the reference first in the
 * block, or binding a reference to the target's position instead does not swap them. */
void AdjustCosRot::UnkSlot2(CameraMode *mode, float) {
    Fn8040Vector3 start;
    Fn8040Vector3 direction;
    float value =
        field_0x30.field_0x18 + (mode->m_points.field_0x18 - field_0x30.field_0x18) * field_0x9C;
    boost::shared_ptr<CharInfo> character = fn_800A8C54(fn_80074194(), mode->field_0xA0).lock();

    if (character) {
        PJSCamera::PJSCameraTargetInfo *target =
            fn_801C0B98(UnkManager_80009548::Instance(), mode->field_0xA0);
        Fn8040Vector3 offset(mode->m_points.m_start - target->field_0x0);
        const Fn8040Vector3 &up = field_0x64.field_0x24;
        start = fn_80358F40(field_0xB0, offset, field_0x9C, up) + target->field_0x0;
        Fn8040Vector3 span(mode->m_points.m_end - mode->m_points.m_start);
        float spanLength = fn_8040CF50(span);
        float length = field_0xC8 + (spanLength - field_0xC8) * field_0x9C;
        fn_8040CE74(&span);
        direction = fn_80358F40(field_0xBC, span, field_0x9C, up);
        fn_8040CE74(&direction);
        fn_8040CE38(&direction, length);
        fn_8000A588(&field_0x64, start, start + direction, value);
    } else {
        fn_8000A588(&field_0x64, mode->m_points.m_start, mode->m_points.m_end, value);
    }
}

/* fn_8000ADD0 passes the accumulated field_0x98 as arg0 and the first float of m_params as arg1,
 * and calls this only while field_0xA4 is 1. fn_8000AF74 sets field_0xA4 to 2 when that float is
 * less than or equal to 0.0f, so arg1 is positive here and the division is not by zero. */
float AdjustCosRot::UnkSlot3(float arg0, float arg1) {
    float cosine = std::cos(lbl_805FAD38 * (arg0 / arg1));
    return 1.0f - 0.5f * (1.0f + cosine);
}

CameraAdjust *AdjustCosRot::Create(const UnkCameraParams_8000B31C &params) {
    return new AdjustCosRot(params);
}

int AdjustCosRot::UnkSlot0() {
    return 4;
}
