#ifndef GAME_ENEMY_ENEMYCOMMONBASE_H
#define GAME_ENEMY_ENEMYCOMMONBASE_H

#include "Game/Enemy/EnemyRefBase.h"
#include "Game/Enemy/EnemyParamCommon.h"
#include "Game/Enemy/EnemyStatusCommon.h"
#include "layout_check.h"

/* Original RTTI name. Combines the referenced enemy with the common parameter (0x104) and status
 * (0x110) components; it adds no virtual slots or members. */
class TEnemyCommonBase : public EnemyRefBase, public EnemyParamCommon, public EnemyStatusCommon {
  public:
    /* The constructor and the destructor are inline: the DOL's copies (0x8018F1D8 and 0x8018E8D4,
     * USA (GUPE8P)) are in BkSoldier's file, the first that calls them. kind is passed on to the
     * bases. */
    TEnemyCommonBase(EnemyKind kind) : EnemyRefBase(kind) {
        SetEnemy(this);
        SetParameter(this);
        SetStatus(this);
    }
    virtual ~TEnemyCommonBase() {}
};
CHECK_SIZEOF_GC(TEnemyCommonBase, 0x1AC);

#endif
