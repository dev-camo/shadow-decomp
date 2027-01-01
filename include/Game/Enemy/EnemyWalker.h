#ifndef GAME_ENEMY_ENEMYWALKER_H
#define GAME_ENEMY_ENEMYWALKER_H

#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/Player/WaitActTypes.h"
#include "layout_check.h"

/* Original RTTI name. EnemyWalker adds eight pure virtual functions and no data members
 * to EnemyWalkerCommon (USA (GUPE8P) vtable 0x8053AFBC, slots 0x238 to 0x254). The names are
 * inferred from EggPawn and GunRobot's placement parameters and the shared wait states. */
class EnemyWalker : public EnemyWalkerCommon {
  public:
    /* The original (0x801AA774) passes kind on to EnemyWalkerCommon's constructor. */
    EnemyWalker(EnemyKind kind);
    virtual ~EnemyWalker();
    virtual float GetWaitActMoveSpeedRatio(WaitActPointIndex index) = 0;
    virtual int GetWaitActType(WaitActPointIndex index) = 0;
    virtual float GetWaitActTime(WaitActPointIndex index) = 0;
    /* Point 0 is the placement position. Points 1 and 2 add XZ offsets. Index 3 picks a
     * random point. The const qualifiers on slots 0x244, 0x248 and 0x254 are inferred.
     * EggPawnBase's GetWaitActPosition (USA 0x8017C494) loads both offsets before storing
     * the first sum. Without const it stores that sum before loading the second offset.
     * It calls GetRandomMoveRange. The const speed getter (EnemyParaFunc slot 0x20) calls
     * GetDashMotion. */
    virtual Vector3 GetWaitActPosition(WaitActPointIndex index) const = 0;
    // Random movement uses Pos1_ActionTime as the range.
    virtual float GetRandomMoveRange() const = 0;
    virtual int GetWaitActMotion(WaitActPointIndex index) = 0;
    virtual WaitActMoveType GetWaitActMoveType() = 0;
    virtual int GetDashMotion() const = 0;
};
CHECK_SIZEOF_GC(EnemyWalker, 0x274);

#endif
