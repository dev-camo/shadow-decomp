#ifndef GAME_ENEMY_AI_GUNSOLDIERAI_H
#define GAME_ENEMY_AI_GUNSOLDIERAI_H

#include "Game/Enemy/AI/SoldierCommonAI.h"
#include "layout_check.h"

namespace GunSoldier {

class GunSoldierBase;

/* Original RTTI name. Defeat leads to ToHinshi. Once the soldier has recovered, both
 * OnStart and OnWait request Thanks. */
class GunSoldierAI : public SoldierCommonAI {
  public:
    virtual ~GunSoldierAI() {}
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnCaution();
    virtual void OnDefeat();
    virtual void OnRecover();

    /* Requests ChaseTarget when unarmed or carrying a knife, otherwise Attack. Name inferred
     * from the state changes in the USA release (GUPE8P, 0x80187DEC). */
    void SelectAttackState();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x8018835C) and then loads and dereferences it without a null
     * test (0x80188388-0x80188390). Its only caller, EnemyTemplate's constructor for GunSoldier
     * (0x80196DB0), constructs the enemy part first (0x80196E0C) and then this part in base mode
     * (0x80196E18). */
    GunSoldierAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunSoldierBase
    // here.
    /* 0x7C */ GunSoldierBase *m_gunSoldier;
};
CHECK_SIZEOF_GC(GunSoldierAI, 0x84);

} // namespace GunSoldier

#endif
