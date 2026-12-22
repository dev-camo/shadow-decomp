#ifndef GAME_ENEMYWALKER_H
#define GAME_ENEMYWALKER_H

#include "Game/EnemyWalkerCommon.h"
#include "layout_check.h"

/* Original RTTI name. Its vtable (0x8053AFBC, USA) appends eight pure slots (0x238-0x254) to
 * EnemyWalkerCommon's; they are named after the first known implementations, EggPawnBase's, whose
 * bodies give the parameter and return types. It adds no members. */
class EnemyWalker : public EnemyWalkerCommon {
  public:
    /* The original (0x801AA774) passes kind on to EnemyWalkerCommon's constructor. */
    EnemyWalker(UnkEnemyKind kind);
    virtual ~EnemyWalker();
    virtual float fn_8017C5CC(int) = 0;
    virtual int fn_8017C5A8(int) = 0;
    virtual float fn_8017C584(int) = 0;
    /* const inferred for 0x244, 0x248 and 0x254: EggPawnBase's override of 0x244 (0x8017C494,
     * USA) loads both offsets through this before it stores the first sum to its local vector;
     * compiled with a non-const this it stores the sum before it loads the second offset. It calls
     * 0x248, and EggPawnBase's const override of EnemyParaFunc's slot 0x20 calls 0x254. */
    virtual Fn8040Vector3 fn_8017C494(int) const = 0;
    virtual float fn_8017C48C() const = 0;
    virtual int fn_8017C3D4(int) = 0;
    virtual int fn_8017C3CC() = 0;
    virtual int fn_8017C70C() const = 0;
};
CHECK_SIZEOF(EnemyWalker, 0x274);

#endif
