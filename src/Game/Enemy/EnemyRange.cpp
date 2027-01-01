/* The enemy's movement limits and search cylinder. Names are inferred from the placement tables and
 * the tests below, that of the file also from the link order: most files of this folder are linked
 * in alphabetical order, and this one stands between EnemyPath.cpp and EnemySetTask.cpp. The
 * compiler emits the last definition first. */
#include "Game/Enemy/EnemyRange.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/Geometry.h"
#include <cmath>

/* With zero rotation and SearchAngle, the search offset points along -Z.
 * The PS2 release calls DegreesToRadians on SearchAngle + 180 (SLUS-21261, 0x4828CC). */
void EnemyBoundary::Setup(const Vector3 &position, const Angle3 &rotation,
                          const EnemySetDataCommon &setData) {
    m_moveArea.center = position;
    m_moveArea.center2D.x = position.x;
    m_moveArea.center2D.z = position.z;
    m_moveArea.radius = setData.moveRange;
    m_moveArea.radiusSquared = setData.moveRange * setData.moveRange;

    m_searchArea.center = position +
                          RotateY(Vector3(0.0f, 0.0f, setData.searchRange),
                                  rotation.y + DegreesToRadians(setData.searchAngle + 180.0f)) +
                          Vector3(0.0f, setData.searchHeightOffset, 0.0f);

    m_searchArea.center2D.x = m_searchArea.center.x;
    m_searchArea.center2D.z = m_searchArea.center.z;
    m_searchArea.radius = setData.searchWidth;
    m_searchArea.radiusSquared = setData.searchWidth * setData.searchWidth;
    m_searchArea.halfHeight = setData.searchHeight;
}

/* BkLarva counts height as well as horizontal distance. The PS2 release
 * also builds a local point from the three coordinates (SLUS-21261, 0x482800). */
bool EnemyBoundary::IsInMoveSphere(const Vector3 &position) const {
    Vector3 point(position.x, position.y, position.z);
    if (DistanceSquared(point, m_moveArea.center) < m_moveArea.radiusSquared) {
        return true;
    }
    return false;
}

bool EnemyBoundary::IsInMoveRange(const Vector3 &position) const {
    Vector3 horizontal(position.x, 0.0f, position.z);
    if (DistanceSquared(horizontal, m_moveArea.center2D) < m_moveArea.radiusSquared) {
        return true;
    }
    return false;
}

/* Points on the side or either cap fall outside the cylinder.
 * The non-const method loads the center height after the register saves (USA 0x801A68DC).
 * With const, the compiler moves the load before the saves. */
bool EnemyBoundary::IsInSearchRange(const Vector3 &position) {
    if (std::fabs(position.y - m_searchArea.center.y) < m_searchArea.halfHeight) {
        Vector3 horizontal(position.x, 0.0f, position.z);
        if (DistanceSquared(horizontal, m_searchArea.center2D) < m_searchArea.radiusSquared) {
            return true;
        }
    }
    return false;
}

/* A flyer's movement area follows its position. Its search cylinder stays in place. */
void EnemyBoundary::SetMoveCenter(const Vector3 &position) {
    m_moveArea.center = position;
    m_moveArea.center2D.x = position.x;
    m_moveArea.center2D.z = position.z;
}
