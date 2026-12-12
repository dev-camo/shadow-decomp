/* The point record of the camera modes (UnkCameraModePoints_8000AA70: a start point, an end point
 * the camera looks at, a roll angle, the view angles and an up direction) with the free functions
 * that read and set it, and the default values its constructor copies (placeholder file name; the
 * original file and the functions' names are unknown, and their behaviour is inferred from their
 * bodies). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/CameraModeUser.h"
#include "Game/AngleConversion.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>

/* The default start and end points, float at 0x18, view angles (in radians) and up direction of a
 * record. */
Fn8040Vector3 lbl_8056EE28(0.0f, 20.0f, 20.0f);
Fn8040Vector3 lbl_8056EE34(0.0f, 0.0f, 0.0f);
const float g_unk805F1708 = 0.0f;
Fn8040Vector2 g_unk805EDFA8(fn_8000AB90(63.25015f), fn_8000AB90(53.130096f));
Fn8040Vector3 lbl_8056EE40(0.0f, 1.0f, 0.0f);

UnkBitFlags_80014E04::UnkBitFlags_80014E04(u32 bits) : m_bits(bits) {}

UnkCameraModePoints_8000AA70::UnkCameraModePoints_8000AA70()
    : m_start(lbl_8056EE28), m_end(lbl_8056EE34), field_0x18(0.0f), field_0x1C(g_unk805EDFA8),
      field_0x24(lbl_8056EE40), field_0x30(0) {}

UnkCameraModePoints_8000AA70::UnkCameraModePoints_8000AA70(const Fn8040Vector3 &start,
                                                           const Fn8040Vector3 &end, float value,
                                                           const Fn8040Vector2 &pair)
    : m_start(start), m_end(end), field_0x18(value), field_0x1C(pair), field_0x24(lbl_8056EE40),
      field_0x30(0) {}

UnkCameraModePoints_8000AA70::~UnkCameraModePoints_8000AA70() {}

extern "C" {

void fn_8000A800(const UnkCameraModePoints_8000AA70 *points, Fn8040Vector3 *side, Fn8040Vector3 *up,
                 Fn8040Vector3 *forward) {
    Fn8040Matrix34 roll;
    Fn8040Vector3 upDirection(points->field_0x24);
    Fn8040Vector3 forwardDirection(fn_8000A3BC(points));
    fn_8040CE74(&forwardDirection);
    Fn8040Vector3 sideDirection(fn_8040CFB8(upDirection, forwardDirection));
    /* The original computes the side direction twice. */
    sideDirection = fn_8040CFB8(upDirection, forwardDirection);
    fn_8040CE74(&sideDirection);
    upDirection = fn_8040CFB8(forwardDirection, sideDirection);

    if (!fn_8000A950(points->field_0x18)) {
        fn_8000A2D4(points, &roll, &forwardDirection);
        sideDirection = fn_8040B67C(roll, sideDirection);
        upDirection = fn_8040B67C(roll, upDirection);
    }

    if (side != 0) {
        *side = sideDirection;
    }
    if (up != 0) {
        *up = upDirection;
    }
    if (forward != 0) {
        *forward = forwardDirection;
    }
}

Fn8040Vector3 fn_8000A7B8(const UnkCameraModePoints_8000AA70 *points) {
    Fn8040Vector3 up;
    fn_8000A800(points, 0, &up, 0);
    return up;
}

Fn8040Vector3 fn_8000A770(const UnkCameraModePoints_8000AA70 *points) {
    Fn8040Vector3 side;
    fn_8000A800(points, &side, 0, 0);
    return side;
}

void fn_8000A6C4(Fn8040Matrix34 *matrix, const UnkCameraModePoints_8000AA70 *points) {
    Fn8040Vector3 side;
    Fn8040Vector3 up;
    Fn8040Vector3 forward;
    fn_8000A800(points, &side, &up, &forward);
    /* The columns are the side, up and forward directions and the start point. */
    Fn8040Matrix34 result;
    result.values[0][0] = side.x;
    result.values[0][1] = up.x;
    result.values[0][2] = forward.x;
    result.values[0][3] = points->m_start.x;
    result.values[1][0] = side.y;
    result.values[1][1] = up.y;
    result.values[1][2] = forward.y;
    result.values[1][3] = points->m_start.y;
    result.values[2][0] = side.z;
    result.values[2][1] = up.z;
    result.values[2][2] = forward.z;
    result.values[2][3] = points->m_start.z;
    *matrix = result;
}

void fn_8000A67C(Fn8040Matrix34 *matrix, const UnkCameraModePoints_8000AA70 *points) {
    fn_8040B33C(matrix, points->m_start, fn_8000A7B8(points), points->m_end);
}

UnkRotation3 fn_8000A610(const UnkCameraModePoints_8000AA70 *points) {
    Fn8040Vector3 direction(fn_8000A3BC(points));
    fn_8040CE74(&direction);
    const Fn8040Vector2 &angles = fn_8040F760(direction);
    return UnkRotation3(angles.x, angles.y, points->field_0x18);
}

void fn_8000A5D4(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 *start,
                 const Fn8040Vector3 *end) {
    points->m_start = *start;
    points->m_end = *end;
}

void fn_8000A588(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 &start,
                 const Fn8040Vector3 &end, float value) {
    points->m_start = start;
    points->m_end = end;
    points->field_0x18 = value;
}

void fn_8000A544(UnkCameraModePoints_8000AA70 *points, const UnkCameraModePoints_8000AA70 *view) {
    points->m_start = view->m_start;
    points->m_end = view->m_end;
    points->field_0x18 = view->field_0x18;
}

void fn_8000A508(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 *offset) {
    fn_8040CFF8(&points->m_start, offset);
    fn_8040CFF8(&points->m_end, offset);
}

void fn_8000A4E0(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 &end) {
    fn_8000A5D4(points, &points->m_start, &end);
}

void fn_8000A49C(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector3 *direction) {
    fn_8000A4E0(points, fn_8040CDD0(&points->m_start, direction));
}

void fn_8000A430(UnkCameraModePoints_8000AA70 *points, float distance) {
    Fn8040Vector3 direction(fn_8000A3BC(points));
    fn_8040CE74(&direction);
    fn_8040CE38(&direction, distance);
    fn_8000A49C(points, &direction);
}

void fn_8000A3F0(UnkCameraModePoints_8000AA70 *points, float angle) {
    points->field_0x1C = fn_8000F41C(angle);
}

Fn8040Vector3 fn_8000A3BC(const UnkCameraModePoints_8000AA70 *points) {
    return fn_8040CD74(&points->m_end, &points->m_start);
}

void fn_8000A304(SonicteamUSA::System::Camera::CameraMode *mode, const UnkRotation3 *angles) {
    float distance = fn_8040CF50(fn_8000A3BC(&mode->m_points));
    Fn8040Vector3 direction(0.0f, 0.0f, -1.0f);
    fn_8040CE38(&direction, distance);
    direction = fn_8040D118(direction, angles->x);
    direction = fn_8040D0AC(direction, angles->y);
    fn_8000A588(&mode->m_points, mode->m_points.m_start,
                fn_8040CDD0(&mode->m_points.m_start, &direction), angles->z);
}

void fn_8000A2D4(const UnkCameraModePoints_8000AA70 *points, Fn8040Matrix34 *matrix,
                 const Fn8040Vector3 *axis) {
    fn_800498A0(matrix, *axis, -points->field_0x18);
}

} // extern "C"
