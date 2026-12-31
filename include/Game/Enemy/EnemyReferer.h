#ifndef GAME_ENEMY_ENEMYREFERER_H
#define GAME_ENEMY_ENEMYREFERER_H

#include "layout_check.h"

class Enemy;

/* Enemy's components share this virtual base (class name from RTTI). EnemyMotionSequenceModule has
 * a separate EnemyReferer at 0x3C. The collision, wall, target and turn helpers appear to have
 * their own copies too. The PS2 release calls one setter on all five (SLUS-21261, 0x378690). */
class EnemyReferer {
  public:
    EnemyReferer() : m_enemy(0) {}

    /* Name inferred. */
    void SetEnemy(Enemy *enemy) {
        m_enemy = enemy;
    }

    /* 0x00 */ Enemy *m_enemy; /* borrowed */
};
CHECK_SIZEOF(EnemyReferer, 0x4);

#endif
