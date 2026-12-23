#ifndef GAME_ENEMYREFBASE_H
#define GAME_ENEMYREFBASE_H

#include "Game/Enemy.h"
#include "Game/EnemyReferer.h"
#include "layout_check.h"

/* Original RTTI name. Adds the shared EnemyReferer virtual base (link at 0x100) to Enemy. The
 * constructor and the destructor are inline: the DOL's copies (0x8018F3F4 and 0x8018E958, USA
 * (GUPE8P)) are in BkSoldier's file, behind those of TEnemyCommonBase, which calls them. */
class EnemyRefBase : public Enemy, public virtual EnemyReferer {
  public:
    EnemyRefBase(UnkEnemyKind kind) : Enemy(kind) {
        m_enemy = this;
    }
    virtual ~EnemyRefBase() {}
};
CHECK_SIZEOF(EnemyRefBase, 0x108);

#endif
