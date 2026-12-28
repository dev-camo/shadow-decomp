/* The view of a camera (Game/CameraView.h) and the default values that its constructors copy. The
 * original file name is unknown, but it sorts before CameraAdjust: the North American Xbox release
 * links the files of a folder in alphabetical order, and this one (0x274A0) stands right before
 * CameraAdjust.cpp (0x27D70) there. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/CameraUtility.h"
#include "Game/CameraView.h"
#include "Game/AngleConversion.h"
#include "Game/NearZero.h"
#include "Game/BitSet.h"
#include "Game/Geometry.h"
#include <dolphin/types.h>

namespace SonicteamUSA {
namespace System {
namespace Camera {

Vector3 g_defaultEye(0.0f, 20.0f, 20.0f);
Vector3 g_defaultLook(0.0f, 0.0f, 0.0f);
const float g_defaultRoll = 0.0f;
ViewAngles g_defaultViewAngles(ToRadians(63.25015f), ToRadians(53.130096f));
Vector3 g_defaultUp(0.0f, 1.0f, 0.0f);

CameraView::CameraView()
    : m_eye(g_defaultEye), m_look(g_defaultLook), m_roll(0.0f), m_viewAngles(g_defaultViewAngles),
      m_up(g_defaultUp), m_flags(0) {}

CameraView::CameraView(const Vector3 &eye, const Vector3 &look, float roll,
                       const ViewAngles &viewAngles)
    : m_eye(eye), m_look(look), m_roll(roll), m_viewAngles(viewAngles), m_up(g_defaultUp),
      m_flags(0) {}

CameraView::~CameraView() {}

void CameraView::GetAxes(Vector3 *side, Vector3 *up, Vector3 *forward) const {
    Matrix34 roll;
    Vector3 upDirection(m_up);
    Vector3 forwardDirection(GetDirection());
    forwardDirection.Normalize();
    Vector3 sideDirection(Cross(upDirection, forwardDirection));
    /* The original computes the side direction twice. */
    sideDirection = Cross(upDirection, forwardDirection);
    sideDirection.Normalize();
    upDirection = Cross(forwardDirection, sideDirection);

    if (!IsNearZero(GetRoll())) {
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

Vector3 CameraView::GetUpAxis() const {
    Vector3 up;
    GetAxes(0, &up, 0);
    return up;
}

Vector3 CameraView::GetSideAxis() const {
    Vector3 side;
    GetAxes(&side, 0, 0);
    return side;
}

Matrix34 CameraView::GetMatrix() const {
    Vector3 side;
    Vector3 up;
    Vector3 forward;
    GetAxes(&side, &up, &forward);
    Matrix34 matrix;
    matrix.values[0][0] = side.x;
    matrix.values[0][1] = up.x;
    matrix.values[0][2] = forward.x;
    matrix.values[0][3] = m_eye.x;
    matrix.values[1][0] = side.y;
    matrix.values[1][1] = up.y;
    matrix.values[1][2] = forward.y;
    matrix.values[1][3] = m_eye.y;
    matrix.values[2][0] = side.z;
    matrix.values[2][1] = up.z;
    matrix.values[2][2] = forward.z;
    matrix.values[2][3] = m_eye.z;
    return matrix;
}

Matrix34 CameraView::GetViewMatrix() const {
    return Matrix34::LookAt(m_eye, GetUpAxis(), m_look);
}

Angle3 CameraView::GetAngles() const {
    Vector3 direction(GetDirection());
    direction.Normalize();
    const Angle2 &angles = ForwardToAngles(direction);
    return Angle3(angles.x, angles.y, m_roll);
}

void CameraView::SetPoints(const Vector3 &eye, const Vector3 &look) {
    m_eye = eye;
    m_look = look;
}

void CameraView::SetPoints(const Vector3 &eye, const Vector3 &look, float roll) {
    m_eye = eye;
    m_look = look;
    m_roll = roll;
}

void CameraView::SetPoints(const CameraView &view) {
    m_eye = view.m_eye;
    m_look = view.m_look;
    m_roll = view.m_roll;
}

void CameraView::Move(const Vector3 &offset) {
    m_eye += offset;
    m_look += offset;
}

void CameraView::SetDirection(const Vector3 &direction) {
    SetLook(m_eye + direction);
}

void CameraView::SetDistance(float distance) {
    Vector3 direction(GetDirection());
    direction.Normalize();
    direction *= distance;
    SetDirection(direction);
}

void CameraView::SetViewAngle(float angle) {
    m_viewAngles = HorizontalToViewAngles(angle);
}

Vector3 CameraView::GetDirection() const {
    return m_look - m_eye;
}

void CameraView::SetAngles(const Angle3 &angles) {
    float distance = GetDirection().Length();
    Vector3 direction(0.0f, 0.0f, -1.0f);
    direction *= distance;
    direction = RotateX(direction, angles.x);
    direction = RotateY(direction, angles.y);
    SetPoints(m_eye, m_eye + direction, angles.z);
}

void CameraView::GetRollMatrix(Matrix34 *matrix, const Vector3 &axis) const {
    SetAxisAngleMatrix(matrix, axis, -GetRoll());
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
