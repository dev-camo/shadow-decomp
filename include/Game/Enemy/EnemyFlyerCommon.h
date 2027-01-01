#ifndef GAME_ENEMY_ENEMYFLYERCOMMON_H
#define GAME_ENEMY_ENEMYFLYERCOMMON_H

#include "Game/Enemy/EnemyCommonBase.h"
#include "Game/Enemy/EnemyDispCommon.h"
#include "Game/Enemy/EnemyMoveFlyer.h"
#include "Game/Enemy/EnemySetBase.h"
#include "layout_check.h"

/* Original RTTI name. Adds the display (0x1A8), flying movement (0x1E8) and set (0x250) components;
 * it adds no virtual slots or members. */
class EnemyFlyerCommon : public TEnemyCommonBase,
                         public EnemyDispCommon,
                         public EnemyMoveFlyer,
                         public TEnemySetBase {
  public:
    /* Defined in the class: the original's copy (0x801908D8, USA) is among the inline copies in
     * BkWingLarge's file. The four stores point the enemy's interface pointers at this
     * object's components. */
    EnemyFlyerCommon(EnemyKind kind) : TEnemyCommonBase(kind) {
        SetEnemy(this);
        SetDisplay(this);
        SetMovement(this);
        SetPlacement(this);
    }
    /* Defined in the class, like FlyerCommonBase's destructor: its copy (0x801905EC) directly
     * follows FlyerCommonBase's (0x8019055C), which calls it (0x801905C0). Because
     * FlyerCommonBase's destructor then calls an inline function, BkWingSmallBase's destructor
     * calls it out of line (0x80191AB4) instead of expanding it. */
    virtual ~EnemyFlyerCommon() {}
};
CHECK_SIZEOF_GC(EnemyFlyerCommon, 0x26C);

#endif
