#ifndef GAME_ENEMY_ENEMYMOVEWALKER_H
#define GAME_ENEMY_ENEMYMOVEWALKER_H

#include "Game/Enemy/EnemyMoveCommon.h"
#include "Game/Enemy/EnemyReferer.h"
#include "layout_check.h"

/* Original RTTI name. Overrides IsFlyer and adds no members. Its own virtual-base link
 * follows EnemyMoveCommon at 0x64. */
class EnemyMoveWalker : public EnemyMoveCommon, public virtual EnemyReferer {
  public:
    /* Defined in the class: the DOL keeps the BkSoldier file's copy (USA (GUPE8P) 0x8018F178). */
    EnemyMoveWalker() {}
    /* Defined in the class: the DOL keeps the EggPawn file's copy (0x8017B570), among that file's
     * copies for EggPawn's vtable. */
    virtual bool IsFlyer() {
        return false;
    }
};
CHECK_SIZEOF_GC(EnemyMoveWalker, 0x6C);

#endif
