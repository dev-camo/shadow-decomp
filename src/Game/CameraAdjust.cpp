/* SonicteamUSA::System::Camera::CameraAdjust (described in Game/CameraAdjust.h), USA (GUPE8P)
 * 0x8000ABA4-0x8000B228. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). The file also holds the copies the
 * link kept of the points record's assignment and the flag word's assignment. */
#include "Game/CameraAdjust.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8000AD08_near_equal.h"
#include "Game/fn_8040_vector_types.h"

using SonicteamUSA::System::Camera::CameraAdjust;
using SonicteamUSA::System::Camera::CameraMode;

UnkBitFlags_80014E04 &UnkBitFlags_80014E04::operator=(const UnkBitFlags_80014E04 &other) {
    m_bits = other.m_bits;
    return *this;
}

CameraAdjust::CameraAdjust(const UnkCameraParams_8000B31C &params)
    : field_0x0(0), m_params(params), field_0x98(0.0f), field_0x9C(0.0f), field_0xA0(0.0f),
      field_0xA4(0), field_0xA8(0) {}

CameraAdjust::~CameraAdjust() {}

void CameraAdjust::fn_8000AF74(const UnkCameraModePoints_8000AA70 *points, CameraMode *mode) {
    field_0x30 = field_0x64 = *points;
    field_0x98 = 0.0f;
    field_0x0 = field_0xA4 = field_0xA8 = 1;

    if (fn_8000B044(m_params.field_0x0) || m_params.field_0x0 <= 0.0f) {
        field_0xA4 = 2;
    }
    if (fn_8000B044(m_params.field_0x4) || m_params.field_0x4 <= 0.0f) {
        field_0xA8 = 2;
    }

    UnkSlot1(points, mode);
}

void fn_8000AF60(UnkCameraModePoints_8000AA70 *record, const Fn8040Vector2 &pair) {
    record->field_0x1C = pair;
}

UnkCameraModePoints_8000AA70 *CameraAdjust::fn_8000ADD0(CameraMode *mode, float delta) {
    if (field_0x0 != 1) {
        return &mode->m_points;
    }

    int firstDone = 0;
    int secondDone = 0;
    field_0x98 += delta;

    if (field_0xA4 == 1) {
        field_0x9C = UnkSlot3(field_0x98, m_params.field_0x0);
        if (field_0x98 > m_params.field_0x0) {
            field_0x9C = 1.0f;
            firstDone = 1;
        }
        fn_8000ABA8(mode);
        UnkSlot2(mode, delta);
        if (firstDone) {
            field_0xA4 = 2;
        }
    } else {
        fn_8000A588(&field_0x64, mode->m_points.m_start, mode->m_points.m_end,
                    mode->m_points.field_0x18);
    }

    if (field_0xA8 == 1) {
        field_0xA0 = UnkSlot4(field_0x98, m_params.field_0x4);
        if (field_0x98 > m_params.field_0x4) {
            field_0xA0 = 1.0f;
            secondDone = 1;
        }
        fn_8000AD90(mode);
        if (secondDone) {
            field_0xA8 = 2;
        }
    } else {
        fn_8000AF60(&field_0x64, mode->m_points.field_0x1C);
    }

    if (field_0xA4 == 2 && field_0xA8 == 2) {
        field_0x0 = 2;
    }
    return &field_0x64;
}

float CameraAdjust::UnkSlot3(float arg0, float arg1) {
    return arg0 / arg1;
}

float CameraAdjust::UnkSlot4(float arg0, float arg1) {
    return arg0 / arg1;
}

void CameraAdjust::fn_8000AD90(CameraMode *mode) {
    const Fn8040Vector2 &from = field_0x30.field_0x1C;
    const Fn8040Vector2 &to = mode->m_points.field_0x1C;
    float x = from.x + field_0xA0 * (to.x - from.x);
    float y = from.y + field_0xA0 * (to.y - from.y);
    field_0x64.field_0x1C.x = x;
    field_0x64.field_0x1C.y = y;
}

void CameraAdjust::fn_8000ABA8(CameraMode *mode) {
    const Fn8040Vector3 &from = field_0x30.field_0x24;
    const Fn8040Vector3 &to = mode->m_points.field_0x24;
    if (fn_8000AD08(&from, &to)) {
        return;
    }

    Fn8040Vector3 axis(fn_8040CFB8(from, to));
    float angle = fn_8040F8FC(&from, &to);
    if (IsNearZero(axis)) {
        /* The cross product's squared length is below 0.0001, so the up vectors are close to
         * parallel: turn about the z axis instead, or about the y axis when the start record's
         * up vector is within the same tolerance of +z. */
        axis = Fn8040Vector3(0.0f, 0.0f, 1.0f);
        if (fn_8000AD08(&axis, &from)) {
            axis = Fn8040Vector3(0.0f, 1.0f, 0.0f);
        }
    }

    Fn8040Matrix34 rotation(fn_8040FD8C(axis, angle * field_0x9C));
    fn_8000ACE4(&field_0x64, fn_8040B67C(rotation, from));
}

void CameraAdjust::UnkSlot6() {}
