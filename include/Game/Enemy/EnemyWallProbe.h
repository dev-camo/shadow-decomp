#ifndef GAME_ENEMY_ENEMYWALLPROBE_H
#define GAME_ENEMY_ENEMYWALLPROBE_H

#include "Game/Enemy/EnemyReferer.h"
#include "Game/System/FlagHistory.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class Enemy;

/* Uses a sphere to push the enemy away from walls. The names are inferred.
 * EnemyReferer holds a borrowed pointer. EnemyMoveCommon.cpp defines the constructor and
 * Setup beside their only caller, EnemyMoveCommon's constructor. Their copies follow it in
 * reverse call order in USA (GUPE8P), Setup at 0x801A5DF0 and EnemyWallProbe at 0x801A5E50.
 * The PS2 release (SLUS-21261) expands both, calling FlagHistory::Reset at 0x3C226C and
 * SetEnemy at 0x3C227C. */
class EnemyWallProbe : public EnemyReferer {
  public:
    inline EnemyWallProbe();
    inline void Setup(Enemy *enemy);
    void Update(const Vector3 &nextPosition);
    bool IsTouchingWall() const {
        return m_contact.GetCurrent();
    }
    const Vector3 &GetDisplacement() const {
        return m_displacement;
    }

    /* 0x04 */ Sonicteam::System::Geometry::Sphere m_sphere;
    /* 0x14 */ Vector3 m_displacement;
    /* 0x20 */ FlagHistory m_contact;
};
CHECK_OFFSETOF(EnemyWallProbe, m_enemy, 0x0);
CHECK_OFFSETOF_GC(EnemyWallProbe, m_sphere, 0x4);
CHECK_OFFSETOF_GC(EnemyWallProbe, m_displacement, 0x14);
CHECK_OFFSETOF_GC(EnemyWallProbe, m_contact, 0x20);
CHECK_SIZEOF_GC(EnemyWallProbe, 0x24);

#endif
