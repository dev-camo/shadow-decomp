/* The view angles for one given angle and the projection of points onto the screen. USA (GUPE8P),
 * Japan (GUPJ8P) and PAL (GUPP8P) 0x8000F2E8-0x8000F860. The file name is inferred: the North
 * American Xbox release links the files of a folder in alphabetical order, and this one (0x2D3F0)
 * follows CameraTargetInfo.cpp (0x2D3B0) there. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/CameraUtility.h"
#include "Game/CameraView.h"
#include "Game/CameraManager.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/CameraScreenManager.h"
#include "Game/Geometry.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::GetScreenRectangle;
using SonicteamUSA::System::Camera::ViewAngles;

namespace SonicteamUSA {
namespace System {
namespace Camera {

Vector3 Transform3DTo2D(const Vector3 &position, int userId) {
    CameraManager *manager = CameraManager::Instance();
    CameraScreenManager *singleton = CameraScreenManager::Instance();
    const Matrix34 &matrix = manager->GetViewMatrix(userId);
    const ViewAngles &viewAngles = manager->GetViewAngles(userId);
    int screen = fn_80271D8C(singleton, userId);

    Vector2 screenScale;
    fn_80272DB0(&screenScale, screen);

    Vector3 projected = matrix * position;

    Vector2 normalized;
    normalized.x = projected.x / -(projected.z * std::tan(0.5f * viewAngles.x)) / screenScale.x;
    normalized.y = projected.y / (projected.z * std::tan(0.5f * viewAngles.y)) / screenScale.y;

    UnkPoint_80272EDC<int> point = fn_8000F4A0(normalized, screen);
    projected.x = point.x;
    projected.y = point.y;
    projected.z = -projected.z;
    return projected;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {

Vector3 fn_8000F57C(const CameraView *view, const Vector3 *position, int arg2) {
    Matrix34 matrix = view->GetViewMatrix();

    Vector2 screenScale;
    fn_80272DB0(&screenScale, arg2);

    Vector3 projected = matrix * *position;
    projected.x =
        projected.x / -(projected.z * std::tan(0.5f * view->m_viewAngles.x)) / screenScale.x;
    projected.y =
        projected.y / (projected.z * std::tan(0.5f * view->m_viewAngles.y)) / screenScale.y;
    return projected;
}

UnkPoint_80272EDC<int> fn_8000F4A0(const Vector2 &position, int screen) {
    UnkRect_80272E94<int> *rect = GetScreenRectangle(screen);
    UnkPoint_80272EDC<int> point;
    point.x = rect->GetX() + (int)(0.5f * (1.0f + position.x) * rect->size.w);
    point.y = rect->GetY() + (int)(0.5f * (1.0f + position.y) * rect->size.h);
    return point;
}

ViewAngles fn_8000F41C(float angle) {
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    return ViewAngles(angle, 2.0f * std::atan(std::tan(0.5f * angle) / lbl_805EA980));
}

ViewAngles fn_8000F2E8(float angle) {
    float diagonal = std::atan(1.0f / lbl_805EA980);
    if (angle > DegreesToRadians(180.0f)) {
        angle = DegreesToRadians(179.0f);
    }
    float tanHalfDiagonal = std::tan(0.5f * angle);
    float tanHalfX = tanHalfDiagonal * std::cos(diagonal);
    float tanHalfY = tanHalfX / lbl_805EA980;
    ViewAngles result;
    result.x = 2.0f * std::atan(tanHalfX);
    result.y = 2.0f * std::atan(tanHalfY);
    return result;
}
}
