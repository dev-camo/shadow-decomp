#ifndef GAME_ENEMY_ENEMYRANGE_H
#define GAME_ENEMY_ENEMYRANGE_H

#include "Game/Enemy/EnemySetData.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include <cstring>

/* Names inferred from the enemy placement parameters. BkLarvaGenerator's
 * constructor is followed by the three inline constructors at 0x8018A374,
 * 0x8018A3CC and 0x8018A3D0 in USA (GUPE8P). Enemy calls the first one too.
 * The empty constructors precede separate clears of the two areas. */
struct EnemyMoveArea {
    EnemyMoveArea() {}

    /* 0x00 */ Vector3 center2D; /* center with y set to zero */
    /* 0x0C */ Vector3 center;
    /* 0x18 */ float radius;
    /* 0x1C */ float radiusSquared;
};
CHECK_SIZEOF_GC(EnemyMoveArea, 0x20);

struct EnemySearchArea {
    EnemySearchArea() {}

    /* 0x00 */ Vector3 center2D;
    /* 0x0C */ Vector3 center;
    /* SearchWidth gives the radius. */
    /* 0x18 */ float radius;
    /* 0x1C */ float radiusSquared;
    /* SearchHeight limits the distance above and below the center. */
    /* 0x20 */ float halfHeight;
};
CHECK_SIZEOF_GC(EnemySearchArea, 0x24);

struct EnemyBoundary {
    EnemyBoundary() {
        memset(&m_moveArea, 0, sizeof(m_moveArea));
        memset(&m_searchArea, 0, sizeof(m_searchArea));
    }

    /* The PS2 release reads the move radius here (SLUS-21261, 0x3B95B0). All seven calls
     * pass the address of the boundary within the enemy. Name and const qualifier inferred. */
    float GetMoveRange() const {
        return m_moveArea.radius;
    }

    /* The calls pass addresses, including BkLarva's call to IsInMoveSphere
     * at USA 0x8018B1E8. References and const qualifiers are inferred. */
    void SetMoveCenter(const Vector3 &position);
    bool IsInSearchRange(const Vector3 &position);
    bool IsInMoveRange(const Vector3 &position) const;
    bool IsInMoveSphere(const Vector3 &position) const;
    /* BkLarvaGenerator passes its copy of the parameters. TEnemySetBase reads the
     * adapter's block directly. Only the first six floats are common to every enemy.
     * Reference and const qualifiers inferred from the two calls. */
    void Setup(const Vector3 &position, const Angle3 &rotation, const EnemySetDataCommon &setData);

    /* 0x00 */ EnemyMoveArea m_moveArea;
    /* 0x20 */ EnemySearchArea m_searchArea;
};
CHECK_SIZEOF_GC(EnemyBoundary, 0x44);

#endif
