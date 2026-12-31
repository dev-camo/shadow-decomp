/* The view angles for one given angle and the projection of points onto the screen. USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000F2E8-0x8000F860. The file name is inferred: the North
 * American Xbox release links the files of a folder in alphabetical order, and this one (0x2D3F0)
 * follows CameraTargetInfo.cpp (0x2D3B0) there. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Camera/CameraView.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Math/Geometry.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {
namespace Camera {

Vector3 Transform3DTo2D(const Vector3 &position, int userId) {
    CameraManager *manager = CameraManager::Instance();
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    const Matrix34 &matrix = manager->GetViewMatrix(userId);
    const ViewAngles &viewAngles = manager->GetViewAngles(userId);
    int screenType = screenManager->GetUserScreenType(userId);

    Vector2 viewAngleScale;
    GetViewAngleScale(&viewAngleScale, screenType);

    Vector3 projected = matrix * position;

    Vector2 normalized;
    normalized.x = projected.x / -(projected.z * std::tan(0.5f * viewAngles.x)) / viewAngleScale.x;
    normalized.y = projected.y / (projected.z * std::tan(0.5f * viewAngles.y)) / viewAngleScale.y;

    Point<int> point = GetScreenPoint(normalized, screenType);
    projected.x = point.x;
    projected.y = point.y;
    projected.z = -projected.z;
    return projected;
}

Vector3 ProjectPosition(const CameraView &view, const Vector3 &position, int screenType) {
    Matrix34 matrix = view.GetViewMatrix();

    Vector2 viewAngleScale;
    GetViewAngleScale(&viewAngleScale, screenType);

    Vector3 projected = matrix * position;
    projected.x =
        projected.x / -(projected.z * std::tan(0.5f * view.m_viewAngles.x)) / viewAngleScale.x;
    projected.y =
        projected.y / (projected.z * std::tan(0.5f * view.m_viewAngles.y)) / viewAngleScale.y;
    return projected;
}

Point<int> GetScreenPoint(const Vector2 &position, int screenType) {
    Rect<int> *rect = GetScreenRectangle(screenType);
    Point<int> point;
    point.x = rect->GetX() + (int)(0.5f * (1.0f + position.x) * rect->size.w);
    point.y = rect->GetY() + (int)(0.5f * (1.0f + position.y) * rect->size.h);
    return point;
}

ViewAngles HorizontalToViewAngles(float angle) {
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    return ViewAngles(angle, 2.0f * std::atan(std::tan(0.5f * angle) / g_aspectRatio));
}

ViewAngles DiagonalToViewAngles(float angle) {
    float diagonal = std::atan(1.0f / g_aspectRatio);
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    float tanHalfDiagonal = std::tan(0.5f * angle);
    float tanHalfX = tanHalfDiagonal * std::cos(diagonal);
    float tanHalfY = tanHalfX / g_aspectRatio;
    ViewAngles result;
    result.x = 2.0f * std::atan(tanHalfX);
    result.y = 2.0f * std::atan(tanHalfY);
    return result;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
