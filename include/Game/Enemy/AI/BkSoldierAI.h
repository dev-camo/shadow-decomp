#ifndef GAME_ENEMY_AI_BKSOLDIERAI_H
#define GAME_ENEMY_AI_BKSOLDIERAI_H

#include "Game/Enemy/AI/SoldierCommonAI.h"
#include "layout_check.h"

class BkSoldierBase;

/* Original RTTI name. EnemyBaseAI::OnStart calls this soldier's OnWait, which handles
 * the first appearance as well as the later waiting states. */
class BkSoldierAI : public SoldierCommonAI {
  public:
    virtual ~BkSoldierAI() {}
    virtual void OnWait();
    virtual void OnCaution();

    /* Requests ChaseTarget when unarmed or carrying a sword, AttackVacuum for the vacuum pod
     * and Attack for other weapons. Name inferred from the state changes in the USA release
     * (GUPE8P, 0x801801AC). */
    void SelectAttackState();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x801806C0) and then loads and dereferences it without a null
     * test (0x801806F8-0x80180700). Its only caller, EnemyTemplate's constructor for BkSoldier
     * (0x8018C9FC), constructs the enemy part first (0x8018CA58) and then this part in base mode
     * (0x8018CA64). */
    BkSoldierAI();

  public:
    // OFFSETPOS and WARP enter AppearHome only once. WarpAppear also sets this flag.
    /* 0x7C */ bool m_appearanceStarted;
    // NearAttack sets this when it repeats a finished attack. It clears the flag on the next
    // update inside the boundary or on exit. The E3 2005 build (G9SJ8P, 0x801DAB78) uses it
    // to resume a stick attack. The name is inferred.
    /* 0x7D */ bool m_nearAttackRestarted;
    // The constructor stores a dynamic_cast of the enemy's display component to BkSoldierBase here.
    /* 0x80 */ BkSoldierBase *m_bkSoldier;
};
CHECK_SIZEOF_GC(BkSoldierAI, 0x88);

#endif
