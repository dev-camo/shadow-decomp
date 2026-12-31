/* EggLastMech::PathNavigator (class, method, member and file names inferred, EggLastMech.h),
 * the boss's part that moves it along a path. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Math/Geometry.h"

namespace EggLastMech {

PathNavigator::PathNavigator(EggLastMech *mech) : m_mech(mech) {
    //! @bug m_direction is not set here, and SelectDirection sets it only when MoveToNearestPoint
    //! finds the path and the vector it gets is not zero. SampleNextPoint then passes the unset
    //! value to AdvanceAlongPath (USA (GUPE8P) 0x8032D5D4, Japan (GUPJ8P) 0x8032DB84, PAL (GUPP8P)
    //! 0x8032EB2C).
    /* Matching workaround: the original leaves m_direction unset. Builds without SHADOW_MATCHING
     * start forward; a later call that finds the path with a zero vector still keeps the value it
     * has. Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
    m_direction = PATH_DIRECTION_FORWARD;
#endif
    PathManager::Instance()->SelectPathByNumber(&m_path, 1);
}

PathNavigator::~PathNavigator() {}

void PathNavigator::SelectDirection(const Vector3 &direction) {
    m_path.MoveToNearestPoint(&m_mech->m_position, &direction, &m_direction, 0.0f);
}

void PathNavigator::SampleNextPoint(Vector3 *outPosition, Vector3 *outDirection) {
    if (!m_path.MoveToNearestPoint(&m_mech->m_position, &g_zeroVector, 0, 0.0f)) {
        return;
    }
    Vector3 pathPosition = m_path.GetPosition();
    float toPath = (pathPosition - m_mech->m_position).Length();
    Angle3 rotation;
    PathManager::Instance()->AdvanceAlongPath(
        &m_path, toPath + m_mech->m_velocity.Length() * m_mech->GetDeltaTime(), m_direction,
        outPosition, &rotation, true);
    if (outDirection) {
        Matrix34 matrix;
        matrix.SetIdentity();
        RotateMatrix(&matrix, &rotation, ROTATE_ORDER_YXZ);
        *outDirection =
            matrix * Vector3(0.0f, 0.0f, m_direction == PATH_DIRECTION_BACKWARD ? 1.0f : -1.0f);
    }
}

} // namespace EggLastMech
