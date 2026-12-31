#ifndef GAME_ENEMY_ENEMYWALLPROBE_H
#define GAME_ENEMY_ENEMYWALLPROBE_H

#include "Game/Enemy/EnemyReferer.h"
#include "Game/System/FlagHistory.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class Enemy;

/* Uses a sphere to push the enemy away from walls. The names are inferred.
 * EnemyReferer holds a borrowed pointer. */
class EnemyWallProbe : public EnemyReferer {
  public:
    EnemyWallProbe();
    void Setup(Enemy *enemy);
    void Update(const Vector3 &nextPosition);
    bool IsTouchingWall() const;
    const Vector3 &GetDisplacement() const;

    /* 0x04 */ Sonicteam::System::Geometry::Sphere m_sphere;
    /* 0x14 */ Vector3 m_displacement;
    /* 0x20 */ FlagHistory m_contact;
};
CHECK_OFFSETOF(EnemyWallProbe, m_enemy, 0x0);
CHECK_OFFSETOF(EnemyWallProbe, m_sphere, 0x4);
CHECK_OFFSETOF(EnemyWallProbe, m_displacement, 0x14);
CHECK_OFFSETOF(EnemyWallProbe, m_contact, 0x20);
CHECK_SIZEOF(EnemyWallProbe, 0x24);

#endif
