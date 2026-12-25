#ifndef GAME_BKWINGLARGEAI_H
#define GAME_BKWINGLARGEAI_H

#include "Game/FlyerCommonAI.h"
#include "layout_check.h"

class BkWingLargeBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x28, 0x3C, 0x44 and 0x58, which FlyerCommonAI
 * inherits or replaces, and the destructor. */
class BkWingLargeAI : public FlyerCommonAI {
  public:
    virtual ~BkWingLargeAI() {}
    virtual void fn_8019DC9C(CharCommand &command);
    virtual void fn_8019D428();
    virtual void fn_8019D278();
    virtual void fn_8019CCB4();

    /* Creates a vehicle of kind 9 when any of bits 4-7 of the placement word at 0x38 is set,
     * otherwise of kind 8 (fn_801B48D4). When one is created, passes it the enemy's position and
     * rotation, calls its fn_801B5CE8, passes SetAdapter::GetRangeWithMargin of the set owner
     * (500.0f without one) to its fn_801B5D1C, plays sound 0x6045 at the enemy's position and calls
     * the display component's slot 0x50 (behaviour from its body). */
    void fn_801811C4();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80181714), then loads it (0x80181744) and dereferences
     * it without a null test (0x80181748). The EnemyTemplate<BkWingLargeBase, BkWingLargeAI>
     * composite (0x8018FF70) constructs its enemy part first (0x8018FFCC) and then this part in
     * base mode (0x8018FFD8). */
    BkWingLargeAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to BkWingLargeBase
    // here.
    /* 0x8C */ BkWingLargeBase *field_0x8C;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    BkWingLargeAI(const BkWingLargeAI &);
    BkWingLargeAI &operator=(const BkWingLargeAI &);
};
CHECK_SIZEOF(BkWingLargeAI, 0x94);

#endif
