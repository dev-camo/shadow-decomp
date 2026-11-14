#ifndef GAME_EGGPAWNAI_H
#define GAME_EGGPAWNAI_H

#include "Game/EnemyWalkerAI.h"
#include "layout_check.h"

class EggPawnBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x38, 0x3C and 0x48 and the destructor. */
class EggPawnAI : public EnemyWalkerAI {
  public:
    EggPawnAI();
    virtual ~EggPawnAI();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D1C8();

    // The constructor stores a dynamic_cast of the enemy's display component to EggPawnBase here.
    /* 0x7C */ EggPawnBase *field_0x7C;
};
CHECK_SIZEOF(EggPawnAI, 0x84);

#endif
