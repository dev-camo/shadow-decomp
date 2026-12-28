/* The collision processes of the camera modes (PJSCamera::Collision), USA (GUPE8P)
 * 0x801C68E8-0x801C72B8. File name inferred from the namespace. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/PJSCameraCollision.h"
#include "Game/CameraMode.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/PJSCameraObstacle.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResult;

namespace PJSCamera {
namespace Collision {

/* How far the tests reach beyond the eye (name inferred). */
static const float s_margin = MetersToUnits(0.2f);

bool ProcessRay2Eye::Update(CameraMode *mode, const Vector3 &headPoint,
                            const Vector3 &targetPosition) {
    return PullEyeBeforeObstacle(mode, headPoint, targetPosition, s_margin);
}

boost::shared_ptr<ProcessBase> CreateProcessRay2Eye() {
    return boost::shared_ptr<ProcessBase>(new ProcessRay2Eye);
}

ProcessDeltaMoveNoLook::ProcessDeltaMoveNoLook() {
    Reset();
}

ProcessDeltaMoveNoLook::~ProcessDeltaMoveNoLook() {}

void ProcessDeltaMoveNoLook::Reset() {
    m_flags.Clear();
    m_flags.Set(FLAG_RESET);
    m_lastEye = g_zeroVector;
}

bool ProcessDeltaMoveNoLook::Update(CameraMode *mode, const Vector3 &headPoint,
                                    const Vector3 &targetPosition) {
    bool foundObstacle = PullEyeIfMoveBlocked(mode, headPoint, targetPosition);

    m_lastEye = mode->m_view.GetEye();
    return foundObstacle;
}

bool ProcessDeltaMoveNoLook::PullEyeIfMoveBlocked(CameraMode *mode, const Vector3 &headPoint,
                                                  const Vector3 &targetPosition) {
    if (m_flags.Test(FLAG_RESET)) {
        bool foundObstacle = PullEyeBeforeObstacle(mode, headPoint, targetPosition, s_margin);

        m_flags.Reset(FLAG_RESET);
        return foundObstacle;
    }

    Vector3 eye(mode->m_view.GetEye());

    if (eye == m_lastEye) {
        return false;
    }

    Vector3 movement(eye - m_lastEye);
    float length = movement.Length();

    movement.Normalize();
    movement *= length + s_margin;

    boost::shared_ptr<CollisionResult> hit(FindObstacle(m_lastEye, m_lastEye + movement));

    if (!hit) {
        return false;
    }
    return PullEyeBeforeObstacle(mode, headPoint, targetPosition, s_margin);
}

boost::shared_ptr<ProcessBase> CreateProcessDeltaMoveNoLook() {
    return boost::shared_ptr<ProcessBase>(new ProcessDeltaMoveNoLook);
}

} // namespace Collision
} // namespace PJSCamera
