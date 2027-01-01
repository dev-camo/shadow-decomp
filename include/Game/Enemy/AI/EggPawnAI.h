#ifndef GAME_ENEMY_AI_EGGPAWNAI_H
#define GAME_ENEMY_AI_EGGPAWNAI_H

#include "Game/Enemy/AI/EnemyWalkerAI.h"
#include "layout_check.h"

class EggPawnBase;

/* Original RTTI name. The pawn dashes when unarmed and uses TukiAttack with the spear.
 * The gun and bazooka share WeaponAttack. */
class EggPawnAI : public EnemyWalkerAI {
  public:
    virtual ~EggPawnAI();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnAttack();

  protected:
    /* Requires the enemy to be bound already, like EnemyWalkerAI's: constructed as the most-derived
     * class it zeroes the virtual EnemyReferer's pointer (0x8017EBE0) and then loads it without a
     * null test. The EggPawn composite (0x8017BCBC) constructs its enemy part first (0x8017BD18)
     * and then this part in base mode (0x8017BD24). */
    EggPawnAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to EggPawnBase here.
    /* 0x7C */ EggPawnBase *m_pawn;
};
CHECK_SIZEOF_GC(EggPawnAI, 0x84);

#endif
