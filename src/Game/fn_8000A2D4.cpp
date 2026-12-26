/* The view of a camera (UnkCameraModePoints_8000AA70) and the default values that its constructors
 * copy (placeholder file name; the original file is unknown). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeUser.h"
#include "Game/AngleConversion.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>

/* The default points, roll, view angles (in radians) and up direction. */
Vector3 lbl_8056EE28(0.0f, 20.0f, 20.0f);
Vector3 lbl_8056EE34(0.0f, 0.0f, 0.0f);
const float g_unk805F1708 = 0.0f;
UnkViewAngles_80171D6C g_unk805EDFA8(fn_8000AB90(63.25015f), fn_8000AB90(53.130096f));
Vector3 lbl_8056EE40(0.0f, 1.0f, 0.0f);

UnkCameraModePoints_8000AA70::UnkCameraModePoints_8000AA70()
    : m_start(lbl_8056EE28), m_end(lbl_8056EE34), m_roll(0.0f), m_viewAngles(g_unk805EDFA8),
      m_up(lbl_8056EE40), field_0x30(0) {}

UnkCameraModePoints_8000AA70::UnkCameraModePoints_8000AA70(const Vector3 &start, const Vector3 &end,
                                                           float roll,
                                                           const UnkViewAngles_80171D6C &viewAngles)
    : m_start(start), m_end(end), m_roll(roll), m_viewAngles(viewAngles), m_up(lbl_8056EE40),
      field_0x30(0) {}

UnkCameraModePoints_8000AA70::~UnkCameraModePoints_8000AA70() {}

void UnkCameraModePoints_8000AA70::GetAxes(Vector3 *side, Vector3 *up, Vector3 *forward) const {
    Matrix34 roll;
    Vector3 upDirection(m_up);
    Vector3 forwardDirection(GetDirection());
    forwardDirection.Normalize();
    Vector3 sideDirection(Cross(upDirection, forwardDirection));
    /* The original computes the side direction twice. */
    sideDirection = Cross(upDirection, forwardDirection);
    sideDirection.Normalize();
    upDirection = Cross(forwardDirection, sideDirection);

    if (!fn_8000A950(GetRoll())) {
        GetRollMatrix(&roll, forwardDirection);
        sideDirection = roll * sideDirection;
        upDirection = roll * upDirection;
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

Vector3 UnkCameraModePoints_8000AA70::GetUpAxis() const {
    Vector3 up;
    GetAxes(0, &up, 0);
    return up;
}

Vector3 UnkCameraModePoints_8000AA70::GetSideAxis() const {
    Vector3 side;
    GetAxes(&side, 0, 0);
    return side;
}

Matrix34 UnkCameraModePoints_8000AA70::GetMatrix() const {
    Vector3 side;
    Vector3 up;
    Vector3 forward;
    GetAxes(&side, &up, &forward);
    Matrix34 matrix;
    matrix.values[0][0] = side.x;
    matrix.values[0][1] = up.x;
    matrix.values[0][2] = forward.x;
    matrix.values[0][3] = m_start.x;
    matrix.values[1][0] = side.y;
    matrix.values[1][1] = up.y;
    matrix.values[1][2] = forward.y;
    matrix.values[1][3] = m_start.y;
    matrix.values[2][0] = side.z;
    matrix.values[2][1] = up.z;
    matrix.values[2][2] = forward.z;
    matrix.values[2][3] = m_start.z;
    return matrix;
}

Matrix34 UnkCameraModePoints_8000AA70::GetViewMatrix() const {
    return Matrix34::LookAt(m_start, GetUpAxis(), m_end);
}

UnkRotation3 UnkCameraModePoints_8000AA70::GetAngles() const {
    Vector3 direction(GetDirection());
    direction.Normalize();
    const UnkRotation2 &angles = ForwardToAngles(direction);
    return UnkRotation3(angles.x, angles.y, m_roll);
}

void UnkCameraModePoints_8000AA70::SetPoints(const Vector3 &start, const Vector3 &end) {
    m_start = start;
    m_end = end;
}

void UnkCameraModePoints_8000AA70::SetPoints(const Vector3 &start, const Vector3 &end, float roll) {
    m_start = start;
    m_end = end;
    m_roll = roll;
}

void UnkCameraModePoints_8000AA70::SetPoints(const UnkCameraModePoints_8000AA70 &view) {
    m_start = view.m_start;
    m_end = view.m_end;
    m_roll = view.m_roll;
}

void UnkCameraModePoints_8000AA70::Move(const Vector3 &offset) {
    m_start += offset;
    m_end += offset;
}

void UnkCameraModePoints_8000AA70::SetDirection(const Vector3 &direction) {
    SetEnd(m_start + direction);
}

void UnkCameraModePoints_8000AA70::SetDistance(float distance) {
    Vector3 direction(GetDirection());
    direction.Normalize();
    direction *= distance;
    SetDirection(direction);
}

void UnkCameraModePoints_8000AA70::SetViewAngle(float angle) {
    m_viewAngles = fn_8000F41C(angle);
}

Vector3 UnkCameraModePoints_8000AA70::GetDirection() const {
    return m_end - m_start;
}

void UnkCameraModePoints_8000AA70::SetAngles(const UnkRotation3 &angles) {
    float distance = GetDirection().Length();
    Vector3 direction(0.0f, 0.0f, -1.0f);
    direction *= distance;
    direction = RotateX(direction, angles.x);
    direction = RotateY(direction, angles.y);
    SetPoints(m_start, m_start + direction, angles.z);
}

void UnkCameraModePoints_8000AA70::GetRollMatrix(Matrix34 *matrix, const Vector3 &axis) const {
    fn_800498A0(matrix, axis, -GetRoll());
}
