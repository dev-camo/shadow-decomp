#ifndef GAME_ENEMY_ENEMYREFBASE_H
#define GAME_ENEMY_ENEMYREFBASE_H

#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyReferer.h"
#include "layout_check.h"

/* Original RTTI name. Adds the shared EnemyReferer virtual base (link at 0x100) to Enemy. The
 * constructor and the destructor are inline: the DOL's copies (0x8018F3F4 and 0x8018E958, USA
 * (GUPE8P)) are in BkSoldier's file, behind those of TEnemyCommonBase, which calls them. */
class EnemyRefBase : public Enemy, public virtual EnemyReferer {
  public:
    EnemyRefBase(EnemyKind kind) : Enemy(kind) {
        SetEnemy(this);
    }
    virtual ~EnemyRefBase() {}
};
CHECK_SIZEOF_GC(EnemyRefBase, 0x108);

#endif
