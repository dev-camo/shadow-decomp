#ifndef GAME_EGGPAWNAI_H
#define GAME_EGGPAWNAI_H

#include "Game/EnemyWalkerAI.h"
#include "layout_check.h"

class EggPawnBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x38, 0x3C and 0x48 and the destructor. */
class EggPawnAI : public EnemyWalkerAI {
  public:
    virtual ~EggPawnAI();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D1C8();

  protected:
    /* Requires the enemy to be bound already, like EnemyWalkerAI's: constructed as the most-derived
     * class it zeroes the virtual EnemyReferer's pointer (0x8017EBE0) and then loads it without a
     * null test. The EggPawn composite (0x8017BCBC) constructs its enemy part first (0x8017BD18)
     * and then this part in base mode (0x8017BD24). */
    EggPawnAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to EggPawnBase here.
    /* 0x7C */ EggPawnBase *field_0x7C;
};
CHECK_SIZEOF(EggPawnAI, 0x84);

#endif
