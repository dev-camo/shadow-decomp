#ifndef GAME_BKWINGSMALLAI_H
#define GAME_BKWINGSMALLAI_H

#include "Game/FlyerCommonAI.h"
#include "layout_check.h"

class BkWingSmallBase;

/* Original RTTI name. Replaces FlyerCommonAI slots 0x3C and 0x44 and the destructor. */
class BkWingSmallAI : public FlyerCommonAI {
  public:
    virtual ~BkWingSmallAI() {}
    virtual void fn_8019D428();
    virtual void fn_8019D278();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80182384), then loads it (0x801823B4) and dereferences
     * it without a null test (0x801823B8). The EnemyTemplate<BkWingSmallBase, BkWingSmallAI>
     * composite (0x8019156C) constructs its enemy part first (0x801915C8) and then this part in
     * base mode (0x801915D4). */
    BkWingSmallAI();

  public:
    // The constructor stores a dynamic_cast to BkWingSmallBase here.
    /* 0x8C */ BkWingSmallBase *field_0x8C;
    /* The Attack state stores the enemy's field_0x6C minus its position here, passes it to
     * field_0x60's fn_8019F2E0 and adds it, normalised and scaled, to the vector that
     * fn_80181F0C returns. */
    /* 0x90 */ Fn8040Vector3 field_0x90;
};
CHECK_SIZEOF(BkWingSmallAI, 0xA0);

#endif
