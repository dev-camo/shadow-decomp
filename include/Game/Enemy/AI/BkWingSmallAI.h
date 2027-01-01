#ifndef GAME_ENEMY_AI_BKWINGSMALLAI_H
#define GAME_ENEMY_AI_BKWINGSMALLAI_H

#include "Game/Enemy/AI/FlyerCommonAI.h"
#include "layout_check.h"

class BkWingSmallBase;

/* Original RTTI name. OnWait uses this enemy's own MoveOnPath or the shared WaitFloating. */
class BkWingSmallAI : public FlyerCommonAI {
  public:
    virtual ~BkWingSmallAI() {}
    virtual void OnWait();
    virtual void OnCaution();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80182384), then loads it (0x801823B4) and dereferences
     * it without a null test (0x801823B8). The EnemyTemplate<BkWingSmallBase, BkWingSmallAI>
     * composite (0x8019156C) constructs its enemy part first (0x801915C8) and then this part in
     * base mode (0x801915D4). */
    BkWingSmallAI();

  public:
    /* 0x8C */ BkWingSmallBase *m_wing; /* the enemy's display component (name inferred) */
    // Vector to the dive target or return point before normalization.
    /* 0x90 */ Vector3 m_toDestination;
};
CHECK_SIZEOF_GC(BkWingSmallAI, 0xA0);

#endif
